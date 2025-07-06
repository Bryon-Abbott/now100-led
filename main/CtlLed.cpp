/*
 * AAT - 
 * 
 */
#include <memory>
#include "freertos/FreeRTOS.h"
#include "freertos/timers.h"
#include "esp_log.h"
#include "util.hpp"
#include "ctlmgr.hpp"
#include "CtlLed.hpp"

#ifdef __cpp_exceptions
namespace aat {
static const char *TAG = "CTLLED";
static const int VERSION = 1.0; 

CtlLed::CtlLed() 
{
    ESP_LOGI(TAG, "CtlLed(): Construct CtlrLed");    
    mCtlPtr->setLocal(true); 
    //ESP_LOGD(TAG, "T(000):CtlLed(): 1 (%p)MsgMgr->desAddr: %p", &(mCtlMgrPtr->mCmdMgr.mMsgMgr), mCtlMgrPtr->mCmdMgr.mMsgMgr.m_send_param->dstAddr);
}

esp_err_t CtlLed::ctlled_init() 
{
    ESP_LOGI(TAG, "ctlled_init(): Create CmdMgr, Init and Connect - %s", mCtlPtr->isLocal() ? "Local" : "Remote");    

    std::shared_ptr<Device> devPtr = mCtlMgrPtr->getDevice(0); // Get Local Controller @ 0
    std::shared_ptr<Ctl> ctlPtr = dynamic_pointer_cast<Ctl>(devPtr);  
    if (ctlPtr != nullptr) {
        ESP_LOGI(TAG, "ctlled_init(): Get Controller - %s", ctlPtr->getName().c_str());     
    } else {
        ESP_LOGE(TAG, "ctlled_init(): Local Controller is NULL - %s", demangle(typeid(*devPtr).name()).c_str());
        return ESP_FAIL;
    }
    ctlPtr->setCtlMgrPtr(mCtlMgrPtr); 

    ESP_LOGI(TAG, "ctlled_init(): Init Complete... ");
    return(ESP_OK);
}

esp_err_t CtlLed::ctlled_configure() {
    std::vector<std::string> ledArray = LEDARRAY; 
    std::vector<uint8_t> pinArray = PINARRAY;

    ESP_LOGI(TAG, "ledbut_configure(): Create Leds/Buttons on  - %s", mCtlPtr->isLocal() ? "Local" : "Remote");    

    for (int i=0; i < LEDCOUNT; i++) 
    {
        std::shared_ptr<Led> ledPtr = std::make_shared<Led>(ledArray[i], LEDVER); 
        mCtlMgrPtr->addDevice(ledPtr);
        ledPtr->mLocCtlIndex = mCtlPtr->mLocCtlIndex; 
        ledPtr->mLocDevIndex = mCtlMgrPtr->getDeviceCount()-1; 
        ledPtr->mPinNum = pinArray[i]; 
        ledPtr->mVersion = LEDVER;
        ledPtr->mStatus = 99;  // ToDo: Remove this.
        ledPtr->setCtlMgrPtr(mCtlMgrPtr);
        ESP_LOGI(TAG, "ledbut_configure(): Create Led Name(%s) Pin(%d) Loc(%d/%d) Rmt(%d/%d)", 
            ledArray[i].c_str(), pinArray[i], 
            ledPtr->mLocCtlIndex, ledPtr->mLocDevIndex, 
            ledPtr->mRmtCtlIndex, ledPtr->mRmtDevIndex
        );
    }
    ESP_LOGI(TAG, "ledbut_configure(): Configure Complete... ");
    return(ESP_OK);
}
/*
 * Connect and Loop thru commands. 
 */
esp_err_t CtlLed::ctlled_cmdloop()
{
    ESP_LOGI(TAG, "ctlled_cmdloop(): Initiate connect sequence ... Mac(" MACSTR ")", MAC2STR(mCtlPtr->mMacAddr)); 
    ESP_LOGI(TAG, "ctlled_cmdloop(): Waiting for connect ... "); 
    vTaskDelay(1000 / portTICK_PERIOD_MS);
    mCtlPtr->reqConnect(); 
    // Connect Message Loop  - 10 Mins
    for (int i=0; i<600; i++) {
        vTaskDelay(1000 / portTICK_PERIOD_MS);
        if (mCtlMgrPtr->isConnected()) break; 
    }
    ESP_LOGI(TAG, "ctlled_cmdloop(): Connected or exceeded wait time. IsConnected: %s ", 
        mCtlMgrPtr->isConnected() ? "true" : "false"); 
    
    mCtlMgrPtr->printDevices(); 

    std::shared_ptr<Device> devPtr = mCtlMgrPtr->getDevice(1); // Get Local LED @ 1
    std::shared_ptr<Led> ledPtr = dynamic_pointer_cast<Led>(devPtr);  
    if (ledPtr == nullptr) {
        ESP_LOGE(TAG, "ctlled_cmdloop(): Local Led is NULL"); 
        return ESP_FAIL;
    } else {
        ESP_LOGI(TAG, "ctlled_cmdloop(): Local Led is %s, Loc(%d/%d) Rmt(%d/%d)", 
            ledPtr->getName().c_str(), 
            ledPtr->mLocCtlIndex, ledPtr->mLocDevIndex, 
            ledPtr->mRmtCtlIndex, ledPtr->mRmtDevIndex
        ); 
    }
    devPtr = mCtlMgrPtr->getDevice(2); // GetRemote Controller 2 
    std::shared_ptr<Ctl> toCtlPtr = dynamic_pointer_cast<Ctl>(devPtr);  
    if (toCtlPtr == nullptr) {
        ESP_LOGE(TAG, "ctlled_cmdloop(): Remote Controller is NULL?"); 
        return ESP_FAIL;
    }    
    toCtlPtr->requestDevices(); 
    vTaskDelay(1000 / portTICK_PERIOD_MS);  // Wait a second 
    mCtlMgrPtr->printDevices(); 
    // vTaskDelay(10000 / portTICK_PERIOD_MS);  // Wait a second 
    devPtr = mCtlMgrPtr->getDevice(3); // Get Local LED @ 1
    std::shared_ptr<Led> rmtLedPtr = dynamic_pointer_cast<Led>(devPtr);  
    if (rmtLedPtr == nullptr) {
        ESP_LOGE(TAG, "ctlled_cmdloop():Remote Led is NULL"); 
        return ESP_FAIL;
    } else {
        ESP_LOGI(TAG, "ctlled_cmdloop(): Remote Led is %s, Loc(%d/%d) Rmt(%d/%d)", 
            rmtLedPtr->getName().c_str(), 
            rmtLedPtr->mLocCtlIndex, rmtLedPtr->mLocDevIndex, 
            rmtLedPtr->mRmtCtlIndex, rmtLedPtr->mRmtDevIndex
        ); 
    }

    AATCommandMessage__LedData cmdMsgLedData = AAT__COMMAND_MESSAGE__LED_DATA__INIT;
    cmdMsgLedData.ledname = (char *)ledPtr->getName().c_str();
    cmdMsgLedData.ledpinnum = ledPtr->mPinNum; 
    cmdMsgLedData.ledversion = ledPtr->mVersion; 
    cmdMsgLedData.ledactivelevel = false;
    cmdMsgLedData.ledblinktype = BLINK_ON;
    AATCommandMessage cmdMsg = AAT__COMMAND_MESSAGE__INIT;
    cmdMsg.devtype = AAT__COMMAND_MESSAGE__DEVICE_TYPE__LED;
    cmdMsg.todevindex = ledPtr->mLocDevIndex;
    cmdMsg.toctlindex = ledPtr->mLocCtlIndex;
    cmdMsg.fromdevindex = NULLDEV;
    cmdMsg.fromctlindex = NULLDEV;

    // Config Local and Remote LED
    cmdMsg.seqnum = 0; 
    cmdMsg.cmdnum = AAT__COMMAND_MESSAGE__COMMAND_NUMBER__CONFIG; 
    cmdMsg.command_data_case = AAT__COMMAND_MESSAGE__COMMAND_DATA_LED_DATA;
    cmdMsg.leddata = &cmdMsgLedData; 
    ledPtr->processCommand(cmdMsg); 
    cmdMsg.seqnum = 0; 
    rmtLedPtr->processCommand(cmdMsg); 

    // Check Status of Local and Remote LED
    cmdMsg.cmdnum = AAT__COMMAND_MESSAGE__COMMAND_NUMBER__GETSTATUS; 
    cmdMsg.command_data_case = AAT__COMMAND_MESSAGE__COMMAND_DATA_LED_DATA;
    // cmdMsg.leddata = &cmdMsgLedData; 
    cmdMsg.todevindex = ledPtr->mLocDevIndex;
    cmdMsg.toctlindex = ledPtr->mLocCtlIndex;
    cmdMsg.fromdevindex = NULLDEV;
    cmdMsg.fromctlindex = NULLDEV;
    ledPtr->processCommand(cmdMsg); 
    rmtLedPtr->processCommand(cmdMsg);

    // cmdMsg.cmdnum = AAT__COMMAND_MESSAGE__COMMAND_NUMBER__ON; 
    // cmdMsgLedData.ledblinktype = BLINK_ON;
    // ledPtr->processCommand(cmdMsg); 
    // rmtLedPtr->processCommand(cmdMsg); 

    ESP_LOGI(TAG, "ctlled_cmdloop(): Looping ... (infinate)");
//    while (1) {
    for (int x = 0; x < 1; x++)  {
        for (int i = BLINK_SLOW; i <= BLINK_FAST; i++) {
            cmdMsg.cmdnum = AAT__COMMAND_MESSAGE__COMMAND_NUMBER__ON; 
            cmdMsgLedData.ledblinktype = i;
            ledPtr->processCommand(cmdMsg); 
            rmtLedPtr->processCommand(cmdMsg); 
            // led_indicator_start(aa_led_handle, i);
            ESP_LOGI(TAG, "start blink - 5 Sec: Type: %d", i);

            vTaskDelay(5000 / portTICK_PERIOD_MS);
            cmdMsg.cmdnum = AAT__COMMAND_MESSAGE__COMMAND_NUMBER__OFF; 
            cmdMsgLedData.ledblinktype = i;  // Turn off current blink type.
            ledPtr->processCommand(cmdMsg); 
            rmtLedPtr->processCommand(cmdMsg); 
            // led_indicator_stop(aa_led_handle, i);
            cmdMsg.cmdnum = AAT__COMMAND_MESSAGE__COMMAND_NUMBER__OFF; 
            cmdMsgLedData.ledblinktype = BLINK_OFF;
            ledPtr->processCommand(cmdMsg); 
            rmtLedPtr->processCommand(cmdMsg); 
            ESP_LOGI(TAG, "stop blink: 5 Sec: Type:%d", i);
            vTaskDelay(5000 / portTICK_PERIOD_MS);
        }
    }

    return(ESP_OK);
}

}  // namespace aat
#endif // __cpp_exceptions
