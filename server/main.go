// Serves the app: static files, compressed ahead of time, held in memory. It keeps no data,
// writes nothing and never reads a path from disk after it has started.
package main

import (
	"bytes"
	"compress/gzip"
	"context"
	"crypto/sha256"
	"encoding/hex"
	"errors"
	"flag"
	"fmt"
	"io/fs"
	"log"
	"net"
	"net/http"
	"os"
	"os/signal"
	"path"
	"strings"
	"syscall"
	"time"
)

type file struct {
	body, zip []byte
	kind, tag string
	cache     string
}

var kinds = map[string]string{
	".html": "text/html; charset=utf-8", ".js": "text/javascript; charset=utf-8", ".css": "text/css; charset=utf-8", ".json": "application/json",
	".wasm": "application/wasm", ".svg": "image/svg+xml", ".png": "image/png", ".jpg": "image/jpeg", ".woff2": "font/woff2",
	".txt": "text/plain; charset=utf-8", ".webmanifest": "application/manifest+json",
}

func load(dir fs.FS) (map[string]*file, error) {
	out := map[string]*file{}
	err := fs.WalkDir(dir, ".", func(p string, d fs.DirEntry, err error) error {
		if err != nil || d.IsDir() {
			return err
		}
		b, err := fs.ReadFile(dir, p)
		if err != nil {
			return err
		}
		sum := sha256.Sum256(b)
		// Always checked with the server, so a new version shows up at once; the service worker does the real caching.
		f := &file{body: b, kind: kinds[path.Ext(p)], tag: hex.EncodeToString(sum[:8]), cache: "no-cache"}
		if f.kind == "" {
			f.kind = "application/octet-stream"
		}
		if strings.HasPrefix(p, "fonts/") {
			f.cache = "public, max-age=31536000, immutable"
		}
		if !strings.HasPrefix(f.kind, "image/png") && !strings.HasPrefix(f.kind, "image/jpeg") && !strings.HasPrefix(f.kind, "font/") {
			var z bytes.Buffer
			w, _ := gzip.NewWriterLevel(&z, gzip.BestCompression)
			_, _ = w.Write(b)
			_ = w.Close()
			if z.Len() < len(b)*9/10 {
				f.zip = z.Bytes()
			}
		}
		out["/"+p] = f
		return nil
	})
	if err == nil && out["/index.html"] == nil {
		err = errors.New("index.html is missing")
	}
	return out, err
}

func handler(files map[string]*file) http.Handler {
	return http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		h := w.Header()
		h.Set("X-Content-Type-Options", "nosniff")
		h.Set("Referrer-Policy", "no-referrer")
		h.Set("Content-Security-Policy", "default-src 'self'; script-src 'self' 'wasm-unsafe-eval'; worker-src 'self' blob:; style-src 'self' 'unsafe-inline'; img-src 'self' data: blob:; connect-src 'self'; object-src 'none'; base-uri 'none'; frame-ancestors 'self'")
		h.Set("Permissions-Policy", "camera=(), microphone=(), geolocation=()")
		if r.Method != http.MethodGet && r.Method != http.MethodHead {
			h.Set("Allow", "GET, HEAD")
			http.Error(w, "Only GET works here", http.StatusMethodNotAllowed)
			return
		}
		if r.URL.Path == "/healthz" {
			_, _ = w.Write([]byte("ok\n"))
			return
		}
		p := r.URL.Path
		if p == "/" {
			p = "/index.html"
		}
		f := files[p]
		if f == nil {
			http.Error(w, "Not found", http.StatusNotFound)
			return
		}
		tag, body := `"`+f.tag+`"`, f.body
		h.Set("Content-Type", f.kind)
		h.Set("Cache-Control", f.cache)
		if f.zip != nil {
			h.Set("Vary", "Accept-Encoding")
			if strings.Contains(r.Header.Get("Accept-Encoding"), "gzip") {
				h.Set("Content-Encoding", "gzip")
				tag, body = `"`+f.tag+`-gz"`, f.zip
			}
		}
		h.Set("ETag", tag)
		if m := r.Header.Get("If-None-Match"); m == tag || m == "W/"+tag {
			h.Del("Content-Encoding")
			w.WriteHeader(http.StatusNotModified)
			return
		}
		h.Set("Content-Length", fmt.Sprint(len(body)))
		if r.Method == http.MethodGet {
			_, _ = w.Write(body)
		}
	})
}

// serve answers until stop is done, then gives the downloads that are under way five seconds to finish. Docker waits ten before it kills.
func serve(stop context.Context, l net.Listener, h http.Handler) error {
	s := &http.Server{Handler: h, ReadHeaderTimeout: 10 * time.Second, ReadTimeout: 20 * time.Second, WriteTimeout: 60 * time.Second, IdleTimeout: 120 * time.Second, MaxHeaderBytes: 16 << 10}
	quiet := make(chan struct{})
	go func() {
		defer close(quiet)
		<-stop.Done()
		c, cancel := context.WithTimeout(context.Background(), 5*time.Second)
		defer cancel()
		_ = s.Shutdown(c)
	}()
	if err := s.Serve(l); !errors.Is(err, http.ErrServerClosed) {
		return err
	}
	<-quiet // Serve returns as soon as Shutdown begins
	return nil
}

func main() {
	dir := flag.String("dir", "/app", "folder with the built app")
	port := flag.String("port", "18436", "port to listen on")
	health := flag.Bool("health", false, "ask a running server whether it is well")
	flag.Parse()
	if v := os.Getenv("PORT"); v != "" {
		*port = v
	}
	if *health {
		c := http.Client{Timeout: 3 * time.Second}
		r, err := c.Get("http://127.0.0.1:" + *port + "/healthz")
		if err != nil || r.StatusCode != 200 {
			os.Exit(1)
		}
		return
	}
	files, err := load(os.DirFS(*dir))
	if err != nil {
		log.Fatalf("Could not read the app: %v", err)
	}
	l, err := net.Listen("tcp", ":"+*port)
	if err != nil {
		log.Fatal(err)
	}
	stop, done := signal.NotifyContext(context.Background(), os.Interrupt, syscall.SIGTERM)
	defer done()
	log.Printf("Manifold is at http://localhost:%s (%d files). Put it behind https to install it on a phone.", *port, len(files))
	if err := serve(stop, l, handler(files)); err != nil {
		log.Fatal(err)
	}
}
