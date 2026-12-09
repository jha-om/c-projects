#include <assert.h>
#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

//   sudo lsof -nP -i[TCP|UDP][:port] | awk 'NR>1 {print $1}' | sort -u

static void usage(const char *program) {
  fprintf(stderr, "Usage: %s [port] [tcp|udp]\n", program);
  fprintf(stderr, "       %s [tcp|udp]\n", program);
}

static int all_digits(const char *s) {
  if (*s == '\0') {
    return 0;
  }
  for (; *s; s++) {
    if (!isdigit((unsigned int)*s)) {
      return 0;
    }
  }
  return 1;
}

static long parse_port(const char *s) {
  if (!all_digits(s)) {
    return -1;
  }

  char *end;
  long port = strtol(s, &end, 10);
  if (*end != '\0' || port < 1 || port > 65535) {
    return -1;
  }
  return port;
}

static const char *parse_protocol(const char *s) {
  if (strcasecmp(s, "tcp") == 0) {
    return "TCP";
  }
  if (strcasecmp(s, "udp") == 0) {
    return "UDP";
  }
  return NULL;
}

static int valid_service(const char *s) {
  size_t len = strlen(s);
  if (len < 1 || len > 15 || s[0] == '-' || s[len - 1] == '-') {
    return 0;
  }
  int has_letter = 0;
  for (; *s; s++) {
    unsigned char c = (unsigned char)*s;
    if (!isalnum(c) && c != '-') {
      return 0;
    }
    has_letter |= isalpha(c) != 0;
  }
  return has_letter;
}

int main(int argc, char **argv) {
  long port = -1;
  const char *protocol = NULL;
  const char *service = NULL;

  if (argc > 3) {
    usage(argv[0]);
    return 1;
  }

  // one argument: either port or protocol
  if (argc == 2) {
    if (all_digits(argv[1])) {
      port = parse_port(argv[1]);
      if (port == -1) {
        fprintf(stderr, "Invalid port: %s (must be 1-65535)\n", argv[1]);
        return 1;
      }
    } else {
      protocol = parse_protocol(argv[1]);

      if (protocol == NULL) {
        service = argv[1];

        if (service == NULL) {
          fprintf(stderr, "Invalid service name: %s (http|https|...\n",
                  argv[1]);
          return 1;
        } else if (service == NULL && protocol == NULL) {
          fprintf(stderr, "Invalid protocol: %s (tcp|udp)\n", argv[1]);
          return 1;
        }
      }
    }
  } else if (argc == 3) {
    // means both protocol and port is given
    if (all_digits(argv[1])) {
      port = parse_port(argv[1]);
      if (port == -1) {
        fprintf(stderr, "Invalid port: %s (must be 1-65535)\n", argv[1]);
        return 1;
      }
    } else {
      service = argv[1];
      if (service == NULL) {
        fprintf(stderr, "Invalid service name: %s (http|https|...\n", argv[1]);
        return 1;
      }
    }
    protocol = parse_protocol(argv[2]);
    if (protocol == NULL) {
      fprintf(stderr, "Invalid protocol: %s (tcp|udp)\n", argv[1]);
      return 1;
    }
  }

  if (service != NULL && port == -1 && !valid_service(service)) {
    fprintf(stderr, "Invalid port or service: %s\n", service);
    return 1;
  }

  char protocol_part[8] = "";
  char port_part[32] = "";

  if (protocol != NULL) {
    snprintf(protocol_part, sizeof(protocol_part), "%s", protocol);
  }

  if (port != -1) {
    snprintf(port_part, sizeof(port_part), ":%ld", port);
  } else if (service != NULL) {
    snprintf(port_part, sizeof(port_part), ":%s", service);
  }

  char command[256];
  int n = snprintf(command, sizeof(command),
                   "lsof -nP -i%s%s | awk 'NR>1 {print $1}' | sort -u",
                   protocol_part, port_part);
  printf("command: %s\n\n", command);

  if (n < 0 || (size_t)n >= sizeof(command)) {
    fprintf(stderr, "comamnd buffer too small.\n");
    return -1;
  }

  fflush(stdout);
  int status = system(command);
  if (status == -1) {
    perror("system() failed.");
    return 1;
  }
  return 0;
}
