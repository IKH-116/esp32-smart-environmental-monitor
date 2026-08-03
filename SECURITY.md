# Security and privacy

## Wi-Fi credentials

The published sketch intentionally contains placeholder Wi-Fi values. Keep real network names and passwords in a private local copy and review the staged diff before every commit.

## Local network scope

The dashboard and REST endpoints are intended for a trusted local network. They do not provide authentication or internet-facing access controls. Do not expose the ESP32 web server directly to the public internet.

## Reporting

If you discover a security issue, report it privately through GitHub's security advisory feature instead of opening a public issue.
