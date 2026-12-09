#include <esp_app_desc.h>
#include <esp_idf_version.h>

extern "C" {

    extern const esp_app_desc_t esp_app_desc
        __attribute__((section(".rodata_desc"), used)) = {

        .magic_word = ESP_APP_DESC_MAGIC_WORD,
        .secure_version = 0,
        .version = FIRMWARE_VERSION,
        .project_name = FIRMWARE_PROJECT,
        .time = __TIME__,
        .date = __DATE__,
        .idf_ver = IDF_VER

    };

}
