# Everything assets/build.sh needs, pinned. Used only to generate files, never shipped.
FROM node:22-bookworm-slim@sha256:be979e5523c76fa4d5ca4ebd3099078f220aa47ec39c48ad5b5df9314debd6eb

RUN apt-get update \
    && apt-get install -y --no-install-recommends python3 python3-pip ca-certificates curl unzip \
    && rm -rf /var/lib/apt/lists/*
RUN pip install --no-cache-dir --break-system-packages \
        pillow==13.0.0 fonttools==4.69.1 resvg_py==0.5.0
RUN npm install --global lv_font_conv@1.5.3 lucide-static@1.83.0

# Inter (SIL OFL 1.1) and Natural Earth land polygons (public domain)
RUN mkdir -p /opt/inter /opt/naturalearth \
    && curl -fsSL -o /tmp/inter.zip https://github.com/rsms/inter/releases/download/v4.1/Inter-4.1.zip \
    && echo "9883fdd4a49d4fb66bd8177ba6625ef9a64aa45899767dde3d36aa425756b11e  /tmp/inter.zip" | sha256sum -c - \
    && unzip -j /tmp/inter.zip extras/ttf/Inter-Regular.ttf extras/ttf/Inter-SemiBold.ttf LICENSE.txt -d /opt/inter \
    && rm /tmp/inter.zip \
    && curl -fsSL -o /opt/naturalearth/land.geojson \
        https://raw.githubusercontent.com/nvkelso/natural-earth-vector/v5.1.2/geojson/ne_110m_land.geojson \
    && echo "9e0729ee253ca7d7a5c4ae9395fb1902264c5377c52e224d13dd85010e2835d9  /opt/naturalearth/land.geojson" | sha256sum -c -
