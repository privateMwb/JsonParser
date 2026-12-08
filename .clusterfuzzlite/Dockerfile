# ============================================================
# .clusterfuzzlite/Dockerfile
# Base image for building the fuzz harnesses under ClusterFuzzLite.
# ============================================================

FROM gcr.io/oss-fuzz-base/base-builder@sha256:d9bf91061d4c1d572020257beac08ab3ec891031ef1b1ca66bc83ca06c34a82e

COPY . $SRC/JsonParser
COPY .clusterfuzzlite/build.sh $SRC/

WORKDIR $SRC/JsonParser
