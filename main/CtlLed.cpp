/*
 * AAT - 
 * 
 */
#include <memory>
#include "freertos/FreeRTOS.h"
#include "freertos/timers.h"
#include "esp_log.h"
#include "ctlmgr.hpp"
#include "CtlLed.hpp"

#ifdef __cpp_exceptions
namespace aat {
static const char *TAG = "CtlLed";
static const int VERSION = 1.0; 

CtlLed::CtlLed() 
{
    ESP_LOGI(TAG, "CtlLed(): Construct CtlrLed");    
    mCtlPtr->setLocal(true); 
    //ESP_LOGD(TAG, "T(000):CtlLed(): 1 (%p)MsgMgr->desAddr: %p", &(mCtlMgrPtr->mCmdMgr.mMsgMgr), mCtlMgrPtr->mCmdMgr.mMsgMgr.m_send_param->dstAddr);
}

esp_err_t CtlLed::ctlled_init() 
{
    //ESP_LOGD(TAG, "ctlled_init: 1 (%p)MsgMgr->desAddr: %p", &(mCtlMgrPtr->mCmdMgr.mMsgMgr), mCtlMgrPtr->mCmdMgr.mMsgMgr.m_send_param->dstAddr);

    ESP_LOGI(TAG, "ctlled_init(): Set CtlMgr for Ctl");
    mCtlPtr->setCtlMgrPtr(mCtlMgrPtr); 
    ESP_LOGI(TAG, "ctlled_init(): Add LEDPTR to device list - %s", mCtlPtr->isLocal() ? "Local" : "Remote");
    mCtlMgrPtr->addDevice(mLedPtr);
    mLedPtr->mLocIndex = mCtlMgrPtr->getDevCount()-1; 
    mLedPtr->mPinNum = 12;
    ESP_LOGI(TAG, "ctlled_init(): Call ctl_connection(): %s, %d", mLedPtr->getName().c_str(), mLedPtr->mLocIndex);

    // mCtlMgrPtr->ctlmgr_init(); 
    
    //ESP_LOGD(TAG, "ctlled_init: 2 (%p)MsgMgr->desAddr: %p", &(mCtlMgrPtr->mCmdMgr.mMsgMgr), mCtlMgrPtr->mCmdMgr.mMsgMgr.m_send_param->dstAddr);
    vTaskDelay(1000 / portTICK_PERIOD_MS);
    mCtlPtr->ctl_connect(); 
    // mCtlMgr.ctlmgr_connect();
    // Wait until connected - 10 Mins
    //ESP_LOGD(TAG, "ctlled_init: 3 (%p)MsgMgr->desAddr: %p", &(mCtlMgrPtr->mCmdMgr.mMsgMgr), mCtlMgrPtr->mCmdMgr.mMsgMgr.m_send_param->dstAddr);
    ESP_LOGI(TAG, "ctlled_init(): Waiting for connect ... ");
    for (int i=0; i<600; i++) {
        vTaskDelay(1000 / portTICK_PERIOD_MS);
        if (mCtlMgrPtr->isConnected()) break; 
        ESP_LOGD(TAG, "ctlled_init(): Connected or exceeded wait time ... ");
    }
    ESP_LOGI(TAG, "ctlled_init(): Connected or exceeded wait time. IsConnected: %s ", 
        mCtlMgrPtr->isConnected() ? "true" : "false"); 

    mCtlMgrPtr->printDevices(); 
    
    ESP_LOGI(TAG, "ctlled_init(): Init Complete... ");
    return(ESP_OK);
}

esp_err_t CtlLed::ctlled_cmdloop()
{
    AATCommandMessage__LedData cmdMsgLedData = AAT__COMMAND_MESSAGE__LED_DATA__INIT;
    cmdMsgLedData.ledname = (char *)mLedPtr->getName().c_str();
    cmdMsgLedData.ledpinnum = mLedPtr->mPinNum; 
    cmdMsgLedData.ledversion = mLedPtr->mVersion; 
    cmdMsgLedData.ledactivelevel = false;
    cmdMsgLedData.ledblinktype = BLINK_ON;
    AATCommandMessage cmdMsg = AAT__COMMAND_MESSAGE__INIT;
    cmdMsg.devtype = AAT__COMMAND_MESSAGE__DEVICE_TYPE__LED;
    cmdMsg.todevindex = NULLDEV;
    cmdMsg.toctlindex = NULLDEV;
    cmdMsg.fromdevindex = mLedPtr->mLocIndex;
    cmdMsg.fromctlindex = mLedPtr->mLocIndex;

    cmdMsg.cmdnum = AAT__COMMAND_MESSAGE__COMMAND_NUMBER__CONFIG; 
    cmdMsg.command_data_case = AAT__COMMAND_MESSAGE__COMMAND_DATA_LED_DATA;
    cmdMsg.leddata = &cmdMsgLedData; 
    mLedPtr->processCommand(&cmdMsg); 

    cmdMsg.cmdnum = AAT__COMMAND_MESSAGE__COMMAND_NUMBER__ON; 
    cmdMsgLedData.ledblinktype = BLINK_ON;
    mLedPtr->processCommand(&cmdMsg); 

    ESP_LOGI(TAG, "ctlled_cmdloop(): Looping ... (infinate)");
    while (1) {
        for (int i = 0; i < BLINK_MAX; i++) {
            cmdMsg.cmdnum = AAT__COMMAND_MESSAGE__COMMAND_NUMBER__ON; 
            // cmdMsgLedData.ledblinktype = BLINK_DOUBLE;
            cmdMsgLedData.ledblinktype = i;
            mLedPtr->processCommand(&cmdMsg); 
            // led_indicator_start(aa_led_handle, i);
            ESP_LOGI(TAG, "start blink: %d", i);
            vTaskDelay(8000 / portTICK_PERIOD_MS);
            cmdMsg.cmdnum = AAT__COMMAND_MESSAGE__COMMAND_NUMBER__OFF; 
//            cmdMsgLedData.ledblinktype = BLINK_OFF;
            cmdMsgLedData.ledblinktype = i;
            mLedPtr->processCommand(&cmdMsg); 
            // led_indicator_stop(aa_led_handle, i);
            ESP_LOGI(TAG, "stop blink: %d", i);
            vTaskDelay(4000 / portTICK_PERIOD_MS);
        }
    }

    return(ESP_OK);
}

}  // namespace aat
#endif // __cpp_exceptions
