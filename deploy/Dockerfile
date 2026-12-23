# The license server. Build it from the top of the repository:
#   docker build -f deploy/Dockerfile -t blood-license-server .
FROM debian:trixie AS build
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates clang curl git libssl-dev lld
ADD https://raw.githubusercontent.com/anomalyco/blood/v0.0.20/tools/install/install.sh /tmp/install.sh
RUN sh /tmp/install.sh --version 0.0.20
ENV PATH="/root/.blood/bin:${PATH}" BLOOD_CPU=generic
WORKDIR /src
COPY . .
RUN blood pkg fetch && blood build server.main -o /blood-license-server

FROM debian:trixie-slim
RUN apt-get update && apt-get install -y --no-install-recommends libssl3t64 && rm -rf /var/lib/apt/lists/* \
    && useradd --system --uid 10001 --home-dir /var/lib/blood-license license \
    && install -d -m 700 -o license -g license /var/lib/blood-license
COPY --from=build /blood-license-server /usr/local/lib/blood-license-server
COPY deploy/entrypoint.sh /usr/local/bin/blood-license-server
# It starts as root only to take over the disk, and runs as `license`.
VOLUME /var/lib/blood-license
# Inside a container it has to listen everywhere. Don't publish this port without HTTPS in front.
ENV BLOOD_LICENSE_LISTEN=0.0.0.0:4180
EXPOSE 4180
ENTRYPOINT ["blood-license-server"]
CMD ["serve"]
