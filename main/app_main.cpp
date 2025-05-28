/*
 * AAT - 
 * 
 */
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/timers.h"
#include "nvs_flash.h"
//#include "esp_event.h"
#include "esp_log.h"
//#include "esp_now.h"

//#include "msgmgr.hpp"
#include "CtlLed.hpp" 
#include "cmdmgr.hpp"

#ifdef __cpp_exceptions
namespace aat {
static const char *TAG = "app_main";
static const int VERSION = 1.0; 

extern "C" {
void app_main(void)
{
    ESP_LOGI(TAG, "app_main(): Starting app_main() ... ");
    CtlLed ctlLed; 
    ctlLed.ctlled_configure(); 
    ctlLed.ctlled_init(); 
    ctlLed.ctlled_cmdloop();
    ESP_LOGI(TAG, "app_main(): Ending app_main() ... ");
}

} // extern "C"
}  // namespace aat
#endif // __cpp_exceptions
