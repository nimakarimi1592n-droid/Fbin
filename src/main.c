#include <stdio.h>
#include <string.h>
#include <unistd.h>

typedef struct notify_request {
    char useless1[45];
    char message[3075];
} notify_request_t;

int sceKernelSendNotificationRequest(int device,
                                     notify_request_t *request,
                                     size_t size,
                                     int blocking);

static int send_notification(const char *message)
{
    notify_request_t request;
    memset(&request, 0, sizeof(request));
    snprintf(request.message, sizeof(request.message), "%s", message);

    return sceKernelSendNotificationRequest(
        0, &request, sizeof(request), 0
    );
}

int main(void)
{
    char message[1024];

    /*
     * Do not hard-code a firmware version or invent a console model.
     * This first safe build reports only facts known at build time.
     * Runtime firmware/model/temperature detection needs verified SDK
     * structures and APIs for the target firmware.
     */
    snprintf(message, sizeof(message),
             "NIMA1592 PS4 INFO v1.0\n"
             "Console: PlayStation 4\n"
             "Firmware: Not queried\n"
             "Model: Not detected\n"
             "Type: Not detected\n"
             "CPU/RAM/Temperature: Not queried\n"
             "Developer: Nima Karimi");

    int result = send_notification(message);
    usleep(1200000);
    int result2 = send_notification(message);

    return (result != 0) ? result : result2;
}
