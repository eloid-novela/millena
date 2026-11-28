FROM ubuntu:24.04 AS builder

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
    && apt-get install -y --no-install-recommends build-essential cmake nlohmann-json3-dev \
    && rm -rf /var/lib/apt/lists/*

# Each compiler process can take ~1 GB; raise with --build-arg JOBS=N if memory allows.
ARG JOBS=2

WORKDIR /src
COPY . .
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
    && cmake --build build --parallel "${JOBS}"

FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive
COPY --from=builder /src/build/millena /usr/local/bin/millena

# Grant only CAP_NET_ADMIN to the binary so it can run as an unprivileged user.
RUN apt-get update \
    && apt-get install -y --no-install-recommends libcap2-bin \
    && setcap cap_net_admin+ep /usr/local/bin/millena \
    && apt-get purge -y libcap2-bin \
    && apt-get autoremove -y \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --system --no-create-home --shell /usr/sbin/nologin millena \
    && install -d -o millena -g millena /var/lib/millena

COPY configs/millena.json /etc/millena/millena.json

USER millena
VOLUME /var/lib/millena

ENTRYPOINT ["/usr/local/bin/millena"]
CMD ["--config", "/etc/millena/millena.json"]
