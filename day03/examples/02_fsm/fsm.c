#include <stdbool.h>
#include <stdio.h>
#include <string.h>

typedef enum {
    IDLE,
    RUNNING,
    FAULT,
    RECOVERY
} RobotState;

typedef enum {
    EVENT_START,
    EVENT_STOP,
    EVENT_ERROR,
    EVENT_RESET,
    EVENT_READY
} RobotEvent;

static const char *state_name(RobotState state)
{
    switch (state) {
    case IDLE:
        return "IDLE";

    case RUNNING:
        return "RUNNING";

    case FAULT:
        return "FAULT";

    case RECOVERY:
        return "RECOVERY";

    default:
        return "UNKNOWN";
    }
}

static bool parse_event(const char *text, RobotEvent *event)
{
    if (strcmp(text, "START") == 0) {
        *event = EVENT_START;
    } else if (strcmp(text, "STOP") == 0) {
        *event = EVENT_STOP;
    } else if (strcmp(text, "ERROR") == 0) {
        *event = EVENT_ERROR;
    } else if (strcmp(text, "RESET") == 0) {
        *event = EVENT_RESET;
    } else if (strcmp(text, "READY") == 0) {
        *event = EVENT_READY;
    } else {
        return false;
    }

    return true;
}

static bool handle_event(RobotState *state, RobotEvent event)
{
    RobotState next = *state;

    switch (*state) {
    case IDLE:
        if (event == EVENT_START) {
            next = RUNNING;
        } else if (event == EVENT_ERROR) {
            next = FAULT;
        }
        break;

    case RUNNING:
        if (event == EVENT_STOP) {
            next = IDLE;
        } else if (event == EVENT_ERROR) {
            next = FAULT;
        }
        break;

    case FAULT:
        if (event == EVENT_RESET) {
            next = RECOVERY;
        }
        break;

    case RECOVERY:
        if (event == EVENT_READY) {
            next = IDLE;
        } else if (event == EVENT_ERROR) {
            next = FAULT;
        }
        break;

    default:
        return false;
    }

    if (next == *state) {
        return false;
    }

    *state = next;

    return true;
}

int main(int argc, char *argv[])
{
    RobotState state = IDLE;

    printf("INITIAL %s\n", state_name(state));

    for (int i = 1; i < argc; ++i) {
        RobotEvent event;

        if (!parse_event(argv[i], &event)) {
            fprintf(stderr, "UNKNOWN %s\n", argv[i]);
            return 2;
        }

        RobotState old_state = state;

        if (handle_event(&state, event)) {
            printf(
                "%s -> %s\n",
                state_name(old_state),
                state_name(state)
            );
        } else {
            printf(
                "REJECT %s at %s\n",
                argv[i],
                state_name(state)
            );
        }
    }

    printf("FINAL %s\n", state_name(state));

    return 0;
}
