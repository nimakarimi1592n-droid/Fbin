#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/time.h>

#include <sysmodule_ex.h>
#include <libnetctl.h>
#include <libhttp.h>
#include <libssl.h>

#define URL "https://dl2.dlget.ir/special/PS4%20APPS/PS4%20Xplorer/PS4-Xplorer_V1.34_www.P30Day.ir.pkg?8649"
#define SAVE_DIR "/data/pkg"
#define SAVE_PATH "/data/pkg/PS4-Xplorer_V1.34.pkg"

#define HTTP_HEAP_SIZE (1024 * 1024)
#define SSL_HEAP_SIZE (128 * 1024)
#define CHUNK_SIZE 16384

typedef struct {
    char useless1[45];
    char message[3075];
} notify_request_t;

extern int sceKernelSendNotificationRequest(
    int device,
    notify_request_t *req,
    size_t size,
    int blocking
);

static void notify(const char *message) {
    notify_request_t req;
    memset(&req, 0, sizeof(req));
    snprintf(req.message, sizeof(req.message), "%s", message);
    sceKernelSendNotificationRequest(0, &req, sizeof(req), 0);
}

static uint64_t get_time_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

static int download_file(uint64_t *downloaded, uint64_t *total) {
    int ssl_id = -1;
    int http_id = -1;
    int tpl = -1;
    int conn = -1;
    int req = -1;
    int result = -1;
    int status = 0;
    int content_type = 0;

    uint64_t content_length = 0;
    uint8_t buffer[CHUNK_SIZE];

    FILE *file = NULL;

    *downloaded = 0;
    *total = 0;

    if (mkdir(SAVE_DIR, 0777) < 0) {
        struct stat st;
        if (stat(SAVE_DIR, &st) < 0 || !S_ISDIR(st.st_mode))
            return -10;
    }

    file = fopen(SAVE_PATH, "wb");
    if (!file)
        return -11;

    ssl_id = sceSslInit(SSL_HEAP_SIZE);
    if (ssl_id < 0) {
        result = -12;
        goto cleanup;
    }

    http_id = sceHttpInit(1, ssl_id, HTTP_HEAP_SIZE);
    if (http_id < 0) {
        result = -13;
        goto cleanup;
    }

    tpl = sceHttpCreateTemplate(
        http_id,
        "NIMA1592-STORE/1.0",
        SCE_HTTP_VERSION_1_1,
        SCE_TRUE
    );

    if (tpl < 0) {
        result = -14;
        goto cleanup;
    }

    conn = sceHttpCreateConnectionWithURL(tpl, URL, SCE_TRUE);
    if (conn < 0) {
        result = -15;
        goto cleanup;
    }

    req = sceHttpCreateRequestWithURL(
        conn,
        SCE_HTTP_METHOD_GET,
        URL,
        0
    );

    if (req < 0) {
        result = -16;
        goto cleanup;
    }

    if (sceHttpSendRequest(req, NULL, 0) < 0) {
        result = -17;
        goto cleanup;
    }

    if (sceHttpGetStatusCode(req, &status) < 0) {
        result = -18;
        goto cleanup;
    }

    if (status != 200) {
        result = -100 - status;
        goto cleanup;
    }

    if (sceHttpGetResponseContentLength(
        req,
        &content_type,
        &content_length
    ) == 0 && content_type == SCE_HTTP_CONTENTLEN_EXIST) {
        *total = content_length;
    }

    while (1) {
        int received = sceHttpReadData(req, buffer, sizeof(buffer));

        if (received < 0) {
            result = -19;
            goto cleanup;
        }

        if (received == 0)
            break;

        if (fwrite(buffer, 1, received, file) != (size_t)received) {
            result = -20;
            goto cleanup;
        }

        *downloaded += received;
    }

    if (fflush(file) != 0) {
        result = -21;
        goto cleanup;
    }

    if (*total > 0 && *downloaded != *total) {
        result = -22;
        goto cleanup;
    }

    result = 0;

cleanup:

    if (file) {
        fclose(file);
        file = NULL;
    }

    if (req >= 0)
        sceHttpDeleteRequest(req);

    if (conn >= 0)
        sceHttpDeleteConnection(conn);

    if (tpl >= 0)
        sceHttpDeleteTemplate(tpl);

    if (http_id >= 0)
        sceHttpTerm(http_id);

    if (ssl_id >= 0)
        sceSslTerm(ssl_id);

    if (result != 0)
        unlink(SAVE_PATH);

    return result;
}

int main(void) {
    int ret;
    uint64_t downloaded = 0;
    uint64_t total = 0;
    uint64_t start;
    uint64_t elapsed;

    char message[1000];

    notify(
        "NIMA1592 STORE\n"
        "Download Started!\n"
        "File: PS4-Xplorer V1.34\n"
        "Destination: /data/pkg/"
    );

    ret = sceSysmoduleLoadModuleInternal(SCE_SYSMODULE_INTERNAL_NETCTL);
    if (ret)
        goto module_error;

    ret = sceSysmoduleLoadModuleInternal(SCE_SYSMODULE_INTERNAL_NET);
    if (ret)
        goto module_error;

    ret = sceSysmoduleLoadModuleInternal(SCE_SYSMODULE_INTERNAL_HTTP);
    if (ret)
        goto module_error;

    ret = sceSysmoduleLoadModuleInternal(SCE_SYSMODULE_INTERNAL_SSL);
    if (ret)
        goto module_error;

    ret = sceNetCtlInit();
    if (ret)
        goto module_error;

    ret = sceNetInit();
    if (ret)
        goto module_error;

    ret = sceNetPoolCreate("nima_store", 1024 * 1024, 0);
    if (ret < 0)
        goto module_error;

    start = get_time_ms();

    ret = download_file(&downloaded, &total);

    elapsed = get_time_ms() - start;

    if (ret == 0) {
        snprintf(
            message,
            sizeof(message),
            "NIMA1592 STORE\n"
            "DOWNLOAD SUCCESS!\n"
            "File: PS4-Xplorer V1.34\n"
            "Downloaded: %llu bytes\n"
            "Time: %llu seconds\n"
            "Path: /data/pkg/PS4-Xplorer_V1.34.pkg\n"
            "Status: SUCCESS",
            (unsigned long long)downloaded,
            (unsigned long long)(elapsed / 1000)
        );

        notify(message);
    } else {
        snprintf(
            message,
            sizeof(message),
            "NIMA1592 STORE\n"
            "DOWNLOAD FAILED!\n"
            "Error: %d\n"
            "Downloaded: %llu bytes\n"
            "Status: FAILED",
            ret,
            (unsigned long long)downloaded
        );

        notify(message);
    }

    return ret;

module_error:

    snprintf(
        message,
        sizeof(message),
        "NIMA1592 STORE\n"
        "INITIALIZATION FAILED!\n"
        "Error: 0x%08X",
        ret
    );

    notify(message);

    return ret;
}
