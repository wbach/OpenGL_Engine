# docker build -t distcc:22.04 .
# docker run -d \
#   --name distcc \
#   --restart unless-stopped \
#   -p 222:22 \
#   -p 3632:3632 \
#   -p 3633:3633 \
#   distcc:22.04

FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive
ENV TZ=Europe/Warsaw
ENV DISTCC_ALLOW="--allow 192.168.0.0/24"

# 1. Instalacja zależności budowania, narzędzi i distcc
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    cmake \
    pkg-config \
    clang-format \
    ccache \
    distcc \
    git \
    net-tools \
    openssh-server \
    htop \
    vim \
    sudo \
    ca-certificates \
    libsdl2-dev \
    libsdl2-net-dev \
    libsdl2-ttf-dev \
    libglew-dev \
    libfreeimage-dev \
    libfreetype6-dev \
    libz-dev \
    minizip \
    && rm -rf /var/lib/apt/lists/*

# 2. Konfiguracja SSHD i użytkownika baszek
RUN mkdir -p /var/run/sshd \
    && useradd -m -s /bin/bash -G sudo baszek \
    && echo "baszek:baszek" | chpasswd \
    && echo "baszek ALL=(ALL) NOPASSWD:ALL" > /etc/sudoers.d/baszek \
    && chmod 0440 /etc/sudoers.d/baszek

# 3. fzf oraz konfiguracja ~/.bashrc dla użytkownika baszek
USER baszek
WORKDIR /home/baszek

RUN git clone --depth 1 https://github.com/junegunn/fzf.git ~/.fzf \
    && ~/.fzf/install --all --no-bash --no-zsh --no-fish || true

RUN cat <<'EOF' >> /home/baszek/.bashrc

# Aliases
alias kop='grep --color=auto ./ -irHne'
alias szukaj='find . -iname'

# Eternal bash history
export HISTFILESIZE=
export HISTSIZE=
export HISTFILE=/home/baszek/.bash_eternal_history
PROMPT_COMMAND="history -a; ${PROMPT_COMMAND:-:}"
EOF

# 4. Symlinki kompilatorów w /usr/lib/distcc (jako root)
USER root
RUN ln -sf /usr/bin/gcc-11 /usr/lib/distcc/cc \
    && ln -sf /usr/bin/g++-11 /usr/lib/distcc/c++ \
    && ln -sf /usr/bin/gcc-11 /usr/lib/distcc/gcc \
    && ln -sf /usr/bin/g++-11 /usr/lib/distcc/g++

EXPOSE 22 3632 3633

# Start SSH w tle oraz distccd na pierwszym planie
CMD service ssh start && exec distccd --daemon --no-detach \
    --port 3632 \
    --stats --stats-port 3633 \
    ${DISTCC_ALLOW} \
    --log-file /tmp/distccd.log