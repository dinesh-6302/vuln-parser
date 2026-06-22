# Builds an image that contains the fuzzable, ASan-instrumented binaries.
#
# The OCI labels below matter for RLENV: when a Mayhem run does not carry the
# git origin/revision directly, rlenv falls back to these image labels
# (org.opencontainers.image.source / .revision) in
# src/rlenv/run_data.py:extract_run_data_from_api_data. The GitHub Actions
# workflow fills SOURCE_URL and SOURCE_REVISION in automatically.

FROM ubuntu:22.04

ARG SOURCE_URL="https://github.com/dinesh-6302/vuln-parser"
ARG SOURCE_REVISION="0000000000000000000000000000000000000000"

LABEL org.opencontainers.image.source="${SOURCE_URL}" \
      org.opencontainers.image.url="${SOURCE_URL}" \
      org.opencontainers.image.revision="${SOURCE_REVISION}" \
      org.opencontainers.image.licenses="MIT"

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        clang \
        make \
        ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY . /src

RUN make clean && make

# Default to running the fuzzer; Mayhem overrides the entrypoint via the
# Mayhemfile cmd. Keeping the binaries at a stable path simplifies the
# Mayhemfile and the RLENV replay scripts.
ENV PATH="/src:${PATH}"
CMD ["/src/fuzz_parser"]
