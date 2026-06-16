FROM golang:1.21-alpine AS builder
WORKDIR /app
COPY go.mod go.sum ./
RUN go mod download
COPY . .
RUN CGO_ENABLED=0 GOOS=linux go build -o /bin/collector ./cmd/collector

FROM gcr.io/distroless/static-debian12
COPY --from=builder /bin/collector /bin/collector
EXPOSE 8090
ENTRYPOINT ["/bin/collector"]
