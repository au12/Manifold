# syntax=docker/dockerfile:1
# The web app and the server are built once, on the machine's own processor, then packed for each platform.
FROM --platform=$BUILDPLATFORM node:24-bookworm-slim AS web
RUN apt-get update && apt-get install -y --no-install-recommends python3-pip && pip install --break-system-packages --no-cache-dir ziglang==0.17.1 && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY VERSION ./
COPY core core
COPY web web
COPY tools/build-web.mjs tools/
ARG VERSION=
RUN VERSION="$VERSION" node tools/build-web.mjs

FROM --platform=$BUILDPLATFORM golang:1.25-alpine AS server
WORKDIR /src
COPY server ./
ARG TARGETOS TARGETARCH
RUN go test ./... && CGO_ENABLED=0 GOOS=$TARGETOS GOARCH=$TARGETARCH go build -trimpath -ldflags="-s -w" -o /firing-order .

FROM scratch
COPY --from=server /firing-order /firing-order
COPY --from=web /src/dist /app
COPY LICENSE /LICENSE
# It stores nothing, so it needs no volume and no root: 99:100 is nobody:users on Unraid.
USER 99:100
EXPOSE 18436
HEALTHCHECK --interval=30s --timeout=4s --start-period=5s CMD ["/firing-order", "-health"]
ENTRYPOINT ["/firing-order"]
