FROM ubuntu:24.04

ARG DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    pkg-config \
    cargo-1.85 \
    rustc-1.85 \
    libgtk-3-dev \
    libibus-1.0-dev \
    ibus \
    libsqlite3-dev \
    libglib2.0-dev \
    libx11-dev \
    libxi-dev \
    fonts-noto-cjk \
    fonts-hanazono \
    fontconfig \
    dpkg-dev \
    gettext \
    python3 \
    xvfb \
    dbus-x11 \
    xauth \
    locales \
    desktop-file-utils \
    shared-mime-info \
    hicolor-icon-theme \
    libglib2.0-bin \
    git \
    ca-certificates \
    curl \
    xdg-utils \
    weston \
    xwayland \
    x11-utils \
    python3-gi \
    gir1.2-ibus-1.0 \
    sudo \
    && rm -rf /var/lib/apt/lists/*

RUN sed -i -E \
      -e 's/^# *(en_US\.UTF-8 UTF-8)/\1/' \
      -e 's/^# *(zh_HK\.UTF-8 UTF-8)/\1/' \
      -e 's/^# *(zh_TW\.UTF-8 UTF-8)/\1/' \
      -e 's/^# *(zh_CN\.UTF-8 UTF-8)/\1/' \
      /etc/locale.gen \
    && locale-gen \
    && fc-cache -f

RUN ln -sf /usr/bin/cargo-1.85 /usr/local/bin/cargo \
    && ln -sf /usr/bin/rustc-1.85 /usr/local/bin/rustc \
    && if [ -x /usr/bin/rustdoc-1.85 ]; then ln -sf /usr/bin/rustdoc-1.85 /usr/local/bin/rustdoc; fi

RUN git config --system --add safe.directory /workspace

ENV LANG=en_US.UTF-8 \
    LC_MESSAGES=en_US.UTF-8 \
    DEBIAN_FRONTEND=noninteractive

WORKDIR /workspace

CMD ["bash"]
