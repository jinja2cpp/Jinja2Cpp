# The speed comparison as a self-contained image: the bare-metal runners have no network.
# Built from the repository root after the benchmarks (docs in bench/README.md, "Bare metal"):
#   docker build -f bench/bencher/Dockerfile --build-arg BIN=build-rel/bench -t jinja2cpp-bench .
FROM ubuntu:24.04
RUN apt-get update && apt-get install -y --no-install-recommends python3 python3-venv libstdc++6 && rm -rf /var/lib/apt/lists/*
WORKDIR /jinja2cpp
COPY test/parity/requirements.txt requirements.txt
RUN python3 -m venv /venv && /venv/bin/pip install --no-cache-dir --require-hashes -r requirements.txt
ARG BIN=build-rel/bench
COPY ${BIN}/jinja2cpp_bench ${BIN}/engines_bench ${BIN}/rust/release/rust_engines_bench bin/
COPY bench bench
ENTRYPOINT ["/venv/bin/python", "bench/bencher/shard.py", "--bin", "bin"]
