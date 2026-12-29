# syntax=docker/dockerfile:1.7
# Commit image for Pixelix (ESP32 LED-matrix firmware, built here as its native host `env:test`).
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# Third-party sources PlatformIO would fetch (platformio.ini / library.json lib_deps), cached once from
# pinned releases under /opt/toolchains/deps so the real build runs offline (SPEC 6.2 item 19). They stay
# uninstrumented-by-choice only in the sense that build.sh compiles them from src/ with the fuzz flags
# where they are part of the target (PNGdec), headers only otherwise (ArduinoJson, mufonts, Unity).
USER root
RUN set -eu; \
    fetch() { n="$1"; url="$2"; sha="$3"; d=/opt/toolchains/deps/$n; mkdir -p "$d/src"; \
      curl -fsSL -o /tmp/dep.tgz "$url"; echo "$sha  /tmp/dep.tgz" | sha256sum -c -; \
      tar -xzf /tmp/dep.tgz --strip-components=1 -C "$d/src"; rm -f /tmp/dep.tgz; chmod -R a+rX "$d"; }; \
    fetch ArduinoJson-6.21.6 https://github.com/bblanchon/ArduinoJson/archive/refs/tags/v6.21.6.tar.gz e03b6dd50d157fa55f6da0957e58b95d3dd450ceac5230072f78f16f2bd6311d; \
    fetch PNGdec-1.1.6       https://github.com/bitbank2/PNGdec/archive/refs/tags/1.1.6.tar.gz          8b1d407536fee17488415215517e4438fdda83948518d8ddeb5e9db1efffc299; \
    fetch mufonts-0.2.0      https://github.com/muwerk/mufonts/archive/refs/tags/0.2.0.tar.gz           9a645209bb0f6f8c7a66c5e7cfc98b8137eafa9814a72145954d35a6d4e44e37; \
    fetch Unity-2.6.0        https://github.com/ThrowTheSwitch/Unity/archive/refs/tags/v2.6.0.tar.gz    aa4c9fb1ae5fc5242f914c65f3557e817e40cb37f04a31e5ff76d1ab89dbf674

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
