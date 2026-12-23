/*
 * SPDX-License-Identifier: BSD-3-Clause
 * Copyright (c) 2026 Analog Devices, Inc.
 *
 * iiod_jtag_tcp - serve the Nios V JTAG-UART on a local TCP port, so libiio
 * clients (osc, iio_info, iio_readdev) can reach a no-OS IIOD running over it.
 *
 * The JTAG-UART is not a serial device on the host: it is reachable only
 * through Intel JTAG Atlantic (libjtag_atlantic.so, shipped with Quartus).
 * juart-terminal is line-oriented and corrupts the binary IIOD framing, and
 * libiio's serial backend cannot open a pseudo-terminal (its modem-line ioctls
 * fail), so this bridge moves raw bytes between the JTAG Atlantic endpoint and
 * one TCP client, and the client uses the network backend:
 *
 *   osc -u ip:127.0.0.1        iio_info -u ip:127.0.0.1
 *
 * Build (no header ships for libjtag_atlantic; the prototypes below match its
 * C++ symbols). QUARTUS is the quartus/ directory of the Quartus Pro install:
 *
 *   g++ -O2 -Wall -o iiod_jtag_tcp iiod_jtag_tcp.cpp \
 *       -L$QUARTUS/linux64 -Wl,-rpath-link,$QUARTUS/../qcore/linux64 \
 *       -ljtag_atlantic
 *
 * Run after programming the FPGA and downloading the ELF, and without
 * juart-terminal open (the JTAG-UART carries IIOD, not a console):
 *
 *   LD_LIBRARY_PATH=$QUARTUS/linux64:$QUARTUS/../qcore/linux64 \
 *       ./iiod_jtag_tcp [--cable c] [--device n] [--instance n] [--port p]
 *
 * --cable, --device and --instance select the JTAG-UART as juart-terminal
 * does (default: the first one found); --port defaults to 30431. One client
 * is served at a time; a new connection replaces the previous one.
 */

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <poll.h>
#include <termios.h>
#include <unistd.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <signal.h>

// ---- JTAG Atlantic API (C++-mangled in libjtag_atlantic.so; no header). ----
// Declared with C++ linkage so the compiler reproduces the library's mangling,
// e.g. jtagatlantic_open -> _Z17jtagatlantic_openPKciiS0_.
struct JTAGATLANTIC;
JTAGATLANTIC *jtagatlantic_open(const char *chain, int device_index,
				int link_instance, const char *app_name);
void jtagatlantic_close(JTAGATLANTIC *link);
int  jtagatlantic_write(JTAGATLANTIC *link, const char *data, unsigned int count);
int  jtagatlantic_flush(JTAGATLANTIC *link);
int  jtagatlantic_read(JTAGATLANTIC *link, char *buffer, unsigned int buffsize);
int  jtagatlantic_bytes_available(JTAGATLANTIC *link);
int  jtagatlantic_get_error(const char **other_info);
void jtagatlantic_get_info(JTAGATLANTIC *link, const char **cable,
			   int *device, int *instance);

static JTAGATLANTIC *g_link;

static void report_jtag_error(const char *what)
{
	const char *info = nullptr;
	int rc = jtagatlantic_get_error(&info);
	fprintf(stderr, "%s: jtag error %d%s%s\n", what, rc,
		info ? " - " : "", info ? info : "");
}

// Write exactly len bytes to a fd, retrying on short writes / EINTR.
static bool write_all(int fd, const char *buf, size_t len)
{
	while (len) {
		ssize_t n = write(fd, buf, len);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			if (errno == EAGAIN) {
				// Socket buffer full; give the reader a moment.
				struct pollfd pfd = { fd, POLLOUT, 0 };
				poll(&pfd, 1, 50);
				continue;
			}
			return false;
		}
		buf += n;
		len -= (size_t)n;
	}
	return true;
}

// Push exactly len bytes into the JTAG Atlantic link (write may be partial).
static bool jtag_write_all(const char *buf, unsigned int len)
{
	while (len) {
		int n = jtagatlantic_write(g_link, buf, len);
		if (n < 0) {
			report_jtag_error("jtagatlantic_write");
			return false;
		}
		if (n == 0) {
			// Link busy; flush what we have and retry shortly.
			jtagatlantic_flush(g_link);
			usleep(1000);
			continue;
		}
		buf += n;
		len -= (unsigned int)n;
	}
	return jtagatlantic_flush(g_link) >= 0;
}


int main(int argc, char **argv)
{
	const char *chain = nullptr;
	int device = -1, instance = -1, port = 30431;

	for (int i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "--cable") && i + 1 < argc)
			chain = argv[++i];
		else if (!strcmp(argv[i], "--device") && i + 1 < argc)
			device = atoi(argv[++i]);
		else if (!strcmp(argv[i], "--instance") && i + 1 < argc)
			instance = atoi(argv[++i]);
		else if (!strcmp(argv[i], "--port") && i + 1 < argc)
			port = atoi(argv[++i]);
		else {
			fprintf(stderr, "usage: %s [--cable c] [--device n] "
				"[--instance n] [--port p]\n", argv[0]);
			return 2;
		}
	}
	signal(SIGPIPE, SIG_IGN);

	g_link = jtagatlantic_open(chain, device, instance, "iiod_jtag_tcp");
	if (!g_link) {
		report_jtag_error("jtagatlantic_open");
		return 1;
	}

	int ls = socket(AF_INET, SOCK_STREAM, 0);
	int one = 1;
	setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
	struct sockaddr_in a = {};
	a.sin_family = AF_INET;
	a.sin_port = htons(port);
	a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	if (bind(ls, (struct sockaddr *)&a, sizeof(a)) || listen(ls, 1)) {
		perror("bind/listen");
		return 1;
	}
	fprintf(stderr, "Bridge up on 127.0.0.1:%d. Connect with:\n"
		"  osc -u ip:127.0.0.1\n", port);

	char buf[4096];
	int cl = -1;
	unsigned long up = 0, down = 0;
	for (;;) {
		struct pollfd pfd[2] = { { ls, POLLIN, 0 }, { cl, POLLIN, 0 } };
		poll(pfd, cl >= 0 ? 2 : 1, 2);

		if (pfd[0].revents & POLLIN) {
			int n = accept(ls, nullptr, nullptr);
			if (n >= 0) {
				if (cl >= 0)
					close(cl);
				cl = n;
				setsockopt(cl, IPPROTO_TCP, TCP_NODELAY, &one,
					   sizeof(one));
				up = down = 0;
				fprintf(stderr, "client connected\n");
			}
		}
		if (cl >= 0 && (pfd[1].revents & (POLLIN | POLLHUP | POLLERR))) {
			ssize_t n = read(cl, buf, sizeof(buf));
			if (n <= 0) {
				fprintf(stderr, "client gone (host->board %lu B, "
					"board->host %lu B)\n", up, down);
				close(cl);
				cl = -1;
			} else {
				up += n;
				if (!jtag_write_all(buf, (unsigned int)n))
					break;
			}
		}

		int avail = jtagatlantic_bytes_available(g_link);
		if (avail < 0) {
			report_jtag_error("jtagatlantic_bytes_available");
			break;
		}
		if (avail > 0) {
			int want = avail > (int)sizeof(buf) ? (int)sizeof(buf) : avail;
			int n = jtagatlantic_read(g_link, buf, want);
			if (n > 0 && cl >= 0) {
				down += n;
				write_all(cl, buf, n);
			}
		}
	}
	jtagatlantic_close(g_link);
	return 1;
}
