# ============================================================
# .clusterfuzzlite/Dockerfile
# Base image for building the fuzz harnesses under ClusterFuzzLite.
# ============================================================

FROM gcr.io/oss-fuzz-base/base-builder@sha256:ef1a4280f887012c6ddd016b51e4452455902aacb2bb0f5d33ff03b9f17be0dd

COPY . $SRC/JsonParser
COPY .clusterfuzzlite/build.sh $SRC/

WORKDIR $SRC/JsonParser
