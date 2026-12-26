package main

import (
	"compress/gzip"
	"context"
	"io"
	"net"
	"net/http"
	"net/http/httptest"
	"strings"
	"testing"
	"testing/fstest"
	"time"
)

func site(t *testing.T) http.Handler {
	t.Helper()
	f, err := load(fstest.MapFS{"index.html": {Data: []byte(strings.Repeat("<p>hello</p>", 200))}, "engine.wasm": {Data: []byte("\x00asm")}, "fonts/a.woff2": {Data: []byte("font")}, "icon.png": {Data: []byte("png")}})
	if err != nil {
		t.Fatal(err)
	}
	return handler(f)
}

func get(h http.Handler, method, path string, head map[string]string) *http.Response {
	r := httptest.NewRequest(method, "http://x"+path, nil)
	for k, v := range head {
		r.Header.Set(k, v)
	}
	w := httptest.NewRecorder()
	h.ServeHTTP(w, r)
	return w.Result()
}

func TestServes(t *testing.T) {
	h := site(t)
	r := get(h, "GET", "/", nil)
	if r.StatusCode != 200 || !strings.HasPrefix(r.Header.Get("Content-Type"), "text/html") {
		t.Fatal(r.StatusCode, r.Header)
	}
	if k := get(h, "GET", "/engine.wasm", nil).Header.Get("Content-Type"); k != "application/wasm" {
		t.Fatal("wasm type", k)
	}
	if !strings.Contains(get(h, "GET", "/fonts/a.woff2", nil).Header.Get("Cache-Control"), "immutable") {
		t.Fatal("fonts should be cached")
	}
	if get(h, "GET", "/healthz", nil).StatusCode != 200 {
		t.Fatal("health")
	}
}

func TestCompressesAndRevalidates(t *testing.T) {
	h := site(t)
	r := get(h, "GET", "/", map[string]string{"Accept-Encoding": "gzip"})
	z, err := gzip.NewReader(r.Body)
	if err != nil {
		t.Fatal(err)
	}
	if b, _ := io.ReadAll(z); !strings.HasPrefix(string(b), "<p>hello") {
		t.Fatal("bad gzip body")
	}
	again := get(h, "GET", "/", map[string]string{"Accept-Encoding": "gzip", "If-None-Match": r.Header.Get("ETag")})
	if again.StatusCode != 304 {
		t.Fatal(again.StatusCode)
	}
}

func TestRefuses(t *testing.T) {
	h := site(t)
	for _, p := range []string{"/../main.go", "/%2e%2e/etc/passwd", "/nope", "/fonts/", "/index.html/"} {
		if c := get(h, "GET", p, nil).StatusCode; c != 404 {
			t.Errorf("%s gave %d", p, c)
		}
	}
	if c := get(h, "POST", "/", nil).StatusCode; c != 405 {
		t.Errorf("POST gave %d", c)
	}
	for _, k := range []string{"Content-Security-Policy", "X-Content-Type-Options"} {
		if get(h, "GET", "/nope", nil).Header.Get(k) == "" {
			t.Errorf("no %s", k)
		}
	}
}

// A container that is updated is stopped while somebody may be loading the page.
func TestStopsAfterTheLastDownload(t *testing.T) {
	l, err := net.Listen("tcp", "127.0.0.1:0")
	if err != nil {
		t.Fatal(err)
	}
	stop, cancel := context.WithCancel(context.Background())
	defer cancel()
	started, done, ended := make(chan struct{}), make(chan struct{}), make(chan error, 1)
	go func() {
		err := serve(stop, l, http.HandlerFunc(func(w http.ResponseWriter, _ *http.Request) {
			close(started)
			time.Sleep(300 * time.Millisecond)
			_, _ = w.Write([]byte("all of it"))
			close(done)
		}))
		select {
		case <-done:
		default:
			t.Error("stopped in the middle of a download")
		}
		ended <- err
	}()
	go func() { <-started; cancel() }()
	r, err := http.Get("http://" + l.Addr().String())
	if err != nil {
		t.Fatal(err)
	}
	defer r.Body.Close()
	if b, err := io.ReadAll(r.Body); err != nil || string(b) != "all of it" {
		t.Fatal(string(b), err)
	}
	if err := <-ended; err != nil {
		t.Fatal(err)
	}
}
