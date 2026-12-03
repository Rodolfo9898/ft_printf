# Linux test image for ft_printf: builds libftprintf.a from scratch, with the flags of
# mk/config.mk (-Wall -Wextra -Werror), and runs tests/mandatory.sh in it, under
# valgrind. The default command is that script: the exit status is the number of
# failed checks. tests/ is copied with the rest (see .dockerignore).
#
#   make docker-mandatory                                  # tests/mandatory.sh in the image
#   make docker-shell                                      # bash inside the image
#   make docker-build && docker run --rm ft_printf-test    # the same, by hand
#   make docker-clean                                      # removes the image
FROM debian:trixie

RUN apt-get update \
	&& DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
		build-essential valgrind \
	&& rm -rf /var/lib/apt/lists/*

WORKDIR /work
COPY . .
RUN make

CMD ["bash", "tests/mandatory.sh"]
