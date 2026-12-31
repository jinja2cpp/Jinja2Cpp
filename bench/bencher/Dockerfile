# The speed comparison as a self-contained image: the bare-metal runners have no network. The build
# context is the directory that stage.sh fills with the programs, Python and libraries of the
# machine that built them, so that a bare-metal run differs from that machine's own run in the
# hardware alone (bench/README.md, "Bare metal").
FROM ubuntu:24.04
COPY root/ /
WORKDIR /jinja2cpp
ENV PYTHONPATH=/jinja2cpp/module LD_LIBRARY_PATH=/jinja2cpp/lib PYTHONDONTWRITEBYTECODE=1
ENTRYPOINT ["/jinja2cpp/interpreter", "bench/bencher/shard.py", "--bin", "bin"]
