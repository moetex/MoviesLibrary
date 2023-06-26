FROM archlinux:latest

RUN pacman -Syu --noconfirm \
    git \
    base-devel

RUN useradd -m user && echo "user ALL=(ALL) NOPASSWD: ALL" >> /etc/sudoers
USER user

WORKDIR /home/user

RUN git clone https://aur.archlinux.org/yay.git \
    && cd yay \
    && makepkg -si --noconfirm

RUN yay -S --noconfirm cmake \
    crow \
    mongo-cxx-driver \
    boost \
    asio \
    ninja


COPY CMakeLists.txt .
COPY movies_library.cpp .

RUN cmake -S . -B build
RUN cmake --build build

CMD ["./build/MoviesLibrary"]


