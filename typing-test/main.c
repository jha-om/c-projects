#define _POSIX_C_SOURCE 200809L
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#define TEST_SECONDS 60.0
#define BAR_WIDTH 30

#define RESET "\033[0m"
#define BOLD "\033[1m"
#define DIM "\033[2m"
#define REVERSE "\033[7m"

#define TITLE_COLOR "\033[1;38;5;220m"
#define HUD_COLOR "\033[38;5;252m"
#define INFO_COLOR "\033[38;5;252m"
#define PROMPT_COLOR "\033[1;38;5;214m"
#define ERROR_COLOR "\033[1;38;5;196m"
#define SUCCESS_COLOR "\033[1;38;5;46m"
#define ERROR_BG "\033[41m"

#define CURSOR_HOME "\033[H"
#define CLEAR_TO_EOL "\033[K"
#define CLEAR_TO_END "\033[J"
#define ERASE_ENTIRE_SCREEN "\033[2J"
#define HIDE_CURSOR "\033[?25l"
#define SHOW_CURSOR "\033[?25h"

const char *passages[] = {
    "The terminal opens like a quiet room where thought can move without "
    "noise, and the cursor waits patiently for each careful keystroke. "
    "programming is not only about speed or clever tricks; it is about "
    "settling into a problem, breaking it into small honest pieces, and "
    "letting the machine repeat what you have clearly explained. In this calm "
    "space, every command is a small intention, every function is a promise, "
    "and every test is a gentle check that the idea still holds together. the "
    "soft rhythm of typing becomes a focus practice where mistakes are not "
    "failures but signals asking you to slow down and understand more deeply "
    "when the colors glow quietly and the screen updates without hurry you "
    "can feel programming patience and attention support each other keep you "
    "breathing steady let your shoulders relax and let each character arrive "
    "with purpose over time, this steady practice builds speed naturally "
    "because accuracy comes first calmness comes next and confidence follow "
    "quietly behind."};

#define PASSAGE_COUNT (sizeof(passages) / sizeof(passages[0]))

static struct termios originalTermios;
static bool rawEnabled = false;
static bool cursorHidden = false;

void showCursor(void) {
  if (cursorHidden) {
    printf(SHOW_CURSOR);
    fflush(stdout);
    cursorHidden = false;
  }
}

void hideCursor(void) {
  if (!cursorHidden) {
    printf(HIDE_CURSOR);
    fflush(stdout);
    cursorHidden = true;
  }
}

void disableRawMode(void) {
  if (rawEnabled) {
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &originalTermios);
    rawEnabled = false;
  }
}

void enableRawMode(void) {
  if (!rawEnabled) {
    if (tcgetattr(STDIN_FILENO, &originalTermios) == -1) {
      return;
    }
    struct termios raw = originalTermios;

    raw.c_lflag &= ~(ICANON | ECHO | ISIG);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) == -1) {
      return;
    }

    rawEnabled = true;
  }
}

void cleanupTerminal(void) {
  showCursor();
  disableRawMode();
}

void clearScreen(void) {
  printf(ERASE_ENTIRE_SCREEN CURSOR_HOME);
  fflush(stdout);
}

double getMonotonicSeconds(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);

  return (double)t.tv_sec + (double)t.tv_nsec / 1000000000.0;
}

void printHeader(void) {
  printf(CLEAR_TO_EOL "\n");
  printf(TITLE_COLOR " ----------------------------------- " RESET CLEAR_TO_EOL
                     "\n");
  printf(TITLE_COLOR "   T Y P I N G  S P E E D  T E S T " RESET CLEAR_TO_EOL
                     "\n");
  printf(TITLE_COLOR " -----------------------------------" RESET CLEAR_TO_EOL
                     "\n");
  printf(CLEAR_TO_EOL "\n");
}

int countCorrect(const char *target, const char *typed, size_t typedLen) {
  size_t targetLen = strlen(target);
  size_t compareLen = typedLen < targetLen ? typedLen : targetLen;

  int correct = 0;

  for (size_t i = 0; i < compareLen; i++) {
    if (typed[i] == target[i]) {
      correct++;
    }
  }

  return correct;
}

double calculateWpm(int correct, double seconds) {
  if (seconds < 1.0) {
    seconds = 1.0;
  }

  double minutes = seconds / 60.0;

  return (correct / 5.0) / minutes;
}

void printTimeBar(double elapsed) {
  if (elapsed < 0.0) {
    elapsed = 0.0;
  }

  if (elapsed > TEST_SECONDS) {
    elapsed = TEST_SECONDS;
  }

  double remaining = TEST_SECONDS - elapsed;

  int filled = (int)((elapsed / TEST_SECONDS) * BAR_WIDTH);

  if (filled > BAR_WIDTH) {
    filled = BAR_WIDTH;
  }

  printf(HUD_COLOR "   [" RESET);

  for (int i = 0; i < BAR_WIDTH; i++) {
    if (i < filled) {
      printf(SUCCESS_COLOR "#" RESET);
    } else {
      printf(DIM "-" RESET);
    }
  }

  printf(HUD_COLOR "] " RESET);

  printf(BOLD "%.1fs elapsed | %.1fs left" RESET CLEAR_TO_EOL "\n", elapsed,
         remaining);
}

void printLiveTyped(const char *target, const char *typed, size_t typedLen) {
  size_t targetLen = strlen(target);

  printf(" ");

  for (size_t i = 0; i < typedLen; i++) {
    if (i < targetLen && typed[i] == target[i]) {
      printf(SUCCESS_COLOR "%c" RESET, typed[i]);
    } else {
      if (typed[i] == ' ') {
        printf(ERROR_BG " " RESET);
      } else {
        printf(ERROR_COLOR "%c" RESET, typed[i]);
      }
    }
  }

  if (typedLen < targetLen) {
    printf(REVERSE "%c" RESET, target[typedLen]);
    printf(DIM "%s" RESET, target + typedLen + 1);
  }

  printf(RESET CLEAR_TO_EOL "\n");
}

void printTestScreen(const char *target, const char *typed, size_t typedLen,
                     double elapsed) {
  printf(CURSOR_HOME);

  printHeader();

  int correct = countCorrect(target, typed, typedLen);
  double wpm = calculateWpm(correct, elapsed);

  double accuracy = 100.0;
  if (typedLen > 0) {
    accuracy = ((double)correct * 100) / (double)typedLen;
  }

  printf(HUD_COLOR " Duration: " RESET BOLD "60 seconds" RESET CLEAR_TO_EOL
                   "\n");
  printf(HUD_COLOR " WPM: " RESET TITLE_COLOR "%.1f" RESET HUD_COLOR
                   "  Accuracy: " RESET TITLE_COLOR "%.1f%%" RESET HUD_COLOR
                   "  Typed: " RESET BOLD "%zu/%zu" RESET CLEAR_TO_EOL "\n",
         wpm, accuracy, typedLen, strlen(target));

  printTimeBar(elapsed);

  printf(CLEAR_TO_EOL "\n");

  printf(
      INFO_COLOR
      " Type the text below. Backspace works. Ctrl+C quits." RESET CLEAR_TO_EOL
      "\n");

  printf(CLEAR_TO_EOL "\n");

  printf(INFO_COLOR " Text:" RESET CLEAR_TO_EOL "\n");

  printLiveTyped(target, typed, typedLen);

  printf(CLEAR_TO_END);
  fflush(stdout);
}

void runTest(const char *target, char *typed, size_t bufferSize,
             size_t *typedLenOut, double *elapsedOut, bool *finishedEarlyOut) {
  size_t targetLen = strlen(target);
  size_t typedLen = 0;

  typed[0] = '\0';

  clearScreen();
  hideCursor();
  enableRawMode();

  double start = getMonotonicSeconds();
  double elapsed = 0.0;

  size_t lastTypedLen = (size_t)-1;
  int lastTenth = -1;

  while (true) {
    elapsed = getMonotonicSeconds() - start;
    if (elapsed >= TEST_SECONDS || typedLen >= targetLen) {
      break;
    }

    int tenth = (int)(elapsed * 10.0);

    if (typedLen != lastTypedLen || tenth != lastTenth) {
      printTestScreen(target, typed, typedLen, elapsed);
      lastTypedLen = typedLen;
      lastTenth = tenth;
    }

    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);

    struct timeval timeout;
    timeout.tv_sec = 0;
    timeout.tv_usec = 100000;

    int ready = select(STDIN_FILENO + 1, &fds, NULL, NULL, &timeout);

    if (ready < 0) {
      continue;
    }

    if (ready > 0) {
      char buffer[64];
      ssize_t n = read(STDIN_FILENO, buffer, sizeof(buffer));

      for (ssize_t i = 0; i < n; i++) {
        char ch = buffer[i];

        if (ch == 3) {
          cleanupTerminal();
          clearScreen();
          printf(TITLE_COLOR " Test Aborted.\n\n" RESET);
          exit(0);
        } else if (ch == 127 || ch == 8) {
          if (typedLen > 0) {
            typedLen--;
            typed[typedLen] = '\0';
          }
        } else if (ch >= 32 && ch < 127) {
          if (typedLen < targetLen && targetLen + 1 < bufferSize) {
            typed[typedLen] = ch;
            typedLen++;
            typed[typedLen] = '\0';
          }
        }

        if (typedLen >= targetLen) {
          break;
        }
      }
    }
  }

  elapsed = getMonotonicSeconds() - start;

  cleanupTerminal();

  bool finishedEarly = typedLen >= targetLen;
  if (!finishedEarly && elapsed > TEST_SECONDS) {
    elapsed = TEST_SECONDS;
  }

  *typedLenOut = typedLen;
  *elapsedOut = elapsed;
  *finishedEarlyOut = finishedEarly;
}

void printStats(int correct, size_t typedLen, size_t targetLen, double seconds,
                double wpm, double accuracy) {
  size_t errors = 0;

  if (typedLen > (size_t)correct) {
    errors = typedLen - (size_t)correct;
  }

  printf(HUD_COLOR " TIME: 	" RESET BOLD "%.2f seconds" RESET CLEAR_TO_EOL
                   "\n",
         seconds);
  printf(HUD_COLOR " WPM: 	" RESET TITLE_COLOR
                   "%.1f seconds" RESET CLEAR_TO_EOL "\n",
         wpm);
  printf(HUD_COLOR " Accuracy: 	" RESET);

  if (accuracy >= 95.0) {
    printf(SUCCESS_COLOR "%.1f%%" RESET CLEAR_TO_EOL "\n", accuracy);
  } else if (accuracy >= 80.0) {
    printf(TITLE_COLOR "%.1f%%" RESET CLEAR_TO_EOL "\n", accuracy);
  } else {
    printf(ERROR_COLOR "%.1f%%" RESET CLEAR_TO_EOL "\n", accuracy);
  }

  printf(HUD_COLOR " Correct:	" RESET BOLD
                   "%d/%zu characters" RESET CLEAR_TO_EOL "\n",
         correct, targetLen);

  printf(HUD_COLOR " Errors:	" RESET BOLD
                   "%zu typed characters" RESET CLEAR_TO_EOL "\n",
         errors);
}

void printRating(double wpm, double accuracy) {
  if (accuracy < 70.0) {
    printf(ERROR_COLOR
           " Focus on accuracy first. Speed will follow." RESET CLEAR_TO_EOL
           "\n\n");
  } else if (wpm >= 80.0) {
    printf(SUCCESS_COLOR " Excellent speed!" RESET CLEAR_TO_EOL "\n\n");
  } else if (wpm >= 60.0) {
    printf(SUCCESS_COLOR
           " Nice! That is a strong typing pace." RESET CLEAR_TO_EOL "\n\n");
  } else if (wpm >= 40.0) {
    printf(TITLE_COLOR " Good work. Keep practicing!" RESET CLEAR_TO_EOL
                       "\n\n");
  } else {
    printf(INFO_COLOR
           " Keep going! Daily practice builds speed." RESET CLEAR_TO_EOL
           "\n\n");
  }
}

bool askPlayAgain(void) {
  char line[32];

  printf(SUCCESS_COLOR "  Play Again? (y/n): " RESET);
  fflush(stdout);

  if (fgets(line, sizeof(line), stdin) == NULL) {
    return false;
  }

  return line[0] == 'y' || line[0] == 'Y';
}

int main(void) {
  atexit(cleanupTerminal);
  srand((unsigned int)time(NULL));

  char input[2048];
  bool play = true;

  clearScreen();

  printf(TITLE_COLOR " Typing Speed test\n\n" RESET);

  while (play) {
    clearScreen();
    printHeader();

    int idx = rand() % (int)PASSAGE_COUNT;
    const char *target = passages[idx];

    printf(INFO_COLOR " The test lasts %f seconds." RESET CLEAR_TO_EOL "\n\n",
           TEST_SECONDS);
    printf(PROMPT_COLOR " Press Enter to start..." RESET);
    fflush(stdout);

    if (fgets(input, sizeof(input), stdin) == NULL) {
      return 0;
    }

    char typed[2048];
    size_t typedLen = 0;
    double elapsed = 0.0;
    bool finishedEarly = false;

    runTest(target, typed, sizeof(typed), &typedLen, &elapsed, &finishedEarly);

    int correct = countCorrect(target, typed, typedLen);
    double wpm = calculateWpm(correct, elapsed);

    double accuracy = 0.0;

    if (typedLen > 0) {
      accuracy = ((double)correct * 100.0) / (double)typedLen;
    }

    if (accuracy > 100.0) {
      accuracy = 100.0;
    }

    clearScreen();
    printHeader();

    if (finishedEarly) {
      printf(SUCCESS_COLOR " You finished the passage early!" RESET CLEAR_TO_EOL
                           "\n\n");
    } else {
      printf(TITLE_COLOR " Time's up!" RESET CLEAR_TO_EOL "\n\n");
    }

    printStats(correct, typedLen, strlen(target), elapsed, wpm, accuracy);
    printRating(wpm, accuracy);

    if (!askPlayAgain()) {
      play = false;
    }

    clearScreen();
  }

  printf(TITLE_COLOR " Thanks for typing!\n\n" RESET);

  return 0;
}
