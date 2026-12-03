
# Ubuntu 26.10 - C++ Development Environment
# Native Linux + Windows cross compilation
#
# Build:
# docker build --build-arg PUB_KEY="$(cat ~/.ssh/id_rsa.pub)" -t dev-env .
#
# Run:
# xhost +local:docker
# docker run -d -p 2222:22 \
#   -e DISPLAY=$DISPLAY \
#   -v /tmp/.X11-unix:/tmp/.X11-unix \
#   --device /dev/dri \
#   -v /home/$USER/Documents/GitHub/OpenGL_Engine/:/var/fpwork/OpenGL_Engine \
#   -v /home/$USER/piServer/:/var/fpwork/piServer \
#   --name game-engine \
#   dev-env
#
# docker exec -it game-engine /bin/bash
# SSH:
# ssh -Y baszek@localhost -p 2222

FROM ubuntu:26.10

ARG PUB_KEY

ENV DEBIAN_FRONTEND=noninteractive
ENV TZ=Europe/Warsaw

# --------------------------------------------------
# System packages
# --------------------------------------------------

RUN apt-get update && apt-get install -y --no-install-recommends \
    # SSH and basic tools
    openssh-server \
    ca-certificates \
    wget \
    curl \
    git \
    sudo \
    mc \
    vim \
    htop \
    fzf \
    xauth \
    # Build tools
    build-essential \
    cmake \
    ninja-build \
    pkg-config \
    gdb \
    ccache \
    autoconf \
    automake \
    libtool \
    gettext \
    zip \
    unzip \
    p7zip-full \
    # Clang
    clang \
    clangd \
    clang-format \
    # distcc
    distcc \
    # MinGW-w64 cross compilation
    mingw-w64 \
    mingw-w64-common \
    mingw-w64-tools \
    binutils-mingw-w64 \
    binutils-mingw-w64-x86-64 \
    binutils-mingw-w64-i686 \
    gcc-mingw-w64-x86-64-posix \
    g++-mingw-w64-x86-64-posix \
    gcc-mingw-w64-i686-posix \
    g++-mingw-w64-i686-posix \
    # SDL2
    libsdl2-dev \
    libsdl2-net-dev \
    libsdl2-ttf-dev \
    # OpenGL / EGL / GLES
    libgl1-mesa-dev \
    libglu1-mesa-dev \
    libegl-dev \
    libgles-dev \
    libxkbcommon-dev \
    libdrm-dev \
    # Graphics libraries
    libglew-dev \
    libassimp-dev \
    libfreeimage-dev \
    libfreetype6-dev \
    libpng-dev \
    libjpeg-dev \
    libtiff-dev \
    # Vulkan
    libvulkan-dev \
    vulkan-tools \
    glslang-tools \
    glslang-dev \
    # wxWidgets
    libwxgtk3.2-dev \
    # GTK / X11
    libgtk-3-dev \
    libx11-dev \
    # GStreamer / audio
    libgstreamer1.0-dev \
    libgstreamer-plugins-base1.0-dev \
    libpulse0 \
    # Other libraries
    zlib1g-dev \
    libminizip-dev \
    libexpat1-dev \
    libssl-dev \
    libcurl4-openssl-dev \
    libxml2-dev \
    libsqlite3-dev \
    # GDAL
    gdal-bin \
    libgdal-dev \
    && rm -rf /var/lib/apt/lists/*

# --------------------------------------------------
# MinGW POSIX as default
# --------------------------------------------------

RUN update-alternatives --set x86_64-w64-mingw32-gcc \
    /usr/bin/x86_64-w64-mingw32-gcc-posix && \
    update-alternatives --set x86_64-w64-mingw32-g++ \
    /usr/bin/x86_64-w64-mingw32-g++-posix && \
    update-alternatives --set i686-w64-mingw32-gcc \
    /usr/bin/i686-w64-mingw32-gcc-posix && \
    update-alternatives --set i686-w64-mingw32-g++ \
    /usr/bin/i686-w64-mingw32-g++-posix

# --------------------------------------------------
# Ccache
# --------------------------------------------------

ENV CCACHE_DIR=/var/cache/ccache
ENV CCACHE_MAXSIZE=5G

RUN mkdir -p /var/cache/ccache && \
    chmod 777 /var/cache/ccache

# --------------------------------------------------
# User
# --------------------------------------------------

RUN useradd -m -s /bin/bash baszek && \
    usermod -aG sudo baszek && \
    echo 'baszek ALL=(ALL) NOPASSWD:ALL' > /etc/sudoers.d/baszek && \
    chmod 0440 /etc/sudoers.d/baszek

# --------------------------------------------------
# SSH configuration
# --------------------------------------------------

RUN mkdir -p /var/run/sshd /etc/ssh/sshd_config.d && \
    printf '%s\n' \
    'PubkeyAuthentication yes' \
    'PasswordAuthentication no' \
    'PermitRootLogin no' \
    'AllowUsers baszek' \
    'X11Forwarding yes' \
    'X11UseLocalhost yes' \
    > /etc/ssh/sshd_config.d/99-dev.conf

# SSH public key
RUN mkdir -p /home/baszek/.ssh && \
    chmod 700 /home/baszek/.ssh && \
    test -n "$PUB_KEY" && \
    echo "$PUB_KEY" > /home/baszek/.ssh/authorized_keys && \
    chmod 600 /home/baszek/.ssh/authorized_keys && \
    chown -R baszek:baszek /home/baszek/.ssh

# --------------------------------------------------
# User shell configuration
# --------------------------------------------------

RUN cat >> /home/baszek/.bashrc <<'EOF'

export PS1="[\u@\h \W]$ "

alias ll='ls -alF'
alias kop='grep --color=auto ./ -irHne'
alias szukaj='find . -iname'

export HISTFILESIZE=-1
export HISTSIZE=-1
export HISTFILE=/home/baszek/.bash_eternal_history

PROMPT_COMMAND="history -a; $PROMPT_COMMAND"

export PATH="/usr/lib/distcc:$PATH"
EOF

# --------------------------------------------------
# fzf
# --------------------------------------------------

USER baszek

RUN git clone --depth 1 https://github.com/junegunn/fzf.git \
    /home/baszek/.fzf && \
    /home/baszek/.fzf/install --all --no-fish --no-zsh

# --------------------------------------------------
# Root shell configuration
# --------------------------------------------------

USER root

RUN cat >> /root/.bashrc <<'EOF'

export PS1="[\u@\h \W]$ "

alias ll='ls -alF'
alias kop='grep --color=auto ./ -irHne'
alias szukaj='find . -iname'

export HISTFILESIZE=-1
export HISTSIZE=-1
export HISTFILE=/root/.bash_eternal_history

PROMPT_COMMAND="history -a; $PROMPT_COMMAND"

export PATH="/usr/lib/distcc:$PATH"
EOF

RUN git clone --depth 1 https://github.com/junegunn/fzf.git \
    /root/.fzf && \
    /root/.fzf/install --all --no-fish --no-zsh

# --------------------------------------------------
# CMake toolchains
# --------------------------------------------------

RUN mkdir -p /opt/toolchains

RUN cat > /opt/toolchains/mingw64.cmake <<'EOF'
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)

set(TOOLCHAIN_PREFIX x86_64-w64-mingw32)

set(CMAKE_C_COMPILER ${TOOLCHAIN_PREFIX}-gcc)
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PREFIX}-g++)
set(CMAKE_RC_COMPILER ${TOOLCHAIN_PREFIX}-windres)

set(CMAKE_FIND_ROOT_PATH /usr/${TOOLCHAIN_PREFIX})

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

set(CMAKE_C_COMPILER_LAUNCHER ccache)
set(CMAKE_CXX_COMPILER_LAUNCHER ccache)
EOF

RUN cat > /opt/toolchains/mingw32.cmake <<'EOF'
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR i686)

set(TOOLCHAIN_PREFIX i686-w64-mingw32)

set(CMAKE_C_COMPILER ${TOOLCHAIN_PREFIX}-gcc)
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PREFIX}-g++)
set(CMAKE_RC_COMPILER ${TOOLCHAIN_PREFIX}-windres)

set(CMAKE_FIND_ROOT_PATH /usr/${TOOLCHAIN_PREFIX})

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

set(CMAKE_C_COMPILER_LAUNCHER ccache)
set(CMAKE_CXX_COMPILER_LAUNCHER ccache)
EOF

# --------------------------------------------------
# Permissions
# --------------------------------------------------

RUN chown -R baszek:baszek /home/baszek

WORKDIR /var/fpwork/

EXPOSE 22

# --------------------------------------------------
# Startup
# --------------------------------------------------

CMD ["/bin/bash", "-lc", "ssh-keygen -A && exec /usr/sbin/sshd -D -e"]
