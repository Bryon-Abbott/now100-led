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
// static const bool delay = true; 
static const bool delay = false; 

namespace aat {
static const char *TAG = "CtlLed";
static const int VERSION = 1.0; 

CtlLed::CtlLed() 
{
    ESP_LOGI(TAG, "CtlLed(): Construct - Name: %s", mCtlPtr->getName().c_str());    
    mCtlPtr->setLocal(true); 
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

    // Register OVerride Callbacks
    // auto scb = std::bind(&CtlLed::cbOverrideLoc_RspStatus, this, std::placeholders::_1);
    for (int i=0; i < LEDCOUNT; i++) 
    {
        ESP_LOGI(TAG, "ledbut_configure(): Create Led Name(%s) Pin(%d)", ledArray[i].c_str(), pinArray[i]);
        std::shared_ptr<Led> ledPtr = std::make_shared<Led>(ledArray[i], LEDVER); 
        mCtlMgrPtr->addDevice(ledPtr);
        ledPtr->mLocCtlIndex = mCtlPtr->mLocCtlIndex; 
        ledPtr->mLocDevIndex = mCtlMgrPtr->getDeviceCount()-1; 
        // Set Rmt Indexes = Loc Indexes indicating a Local Instance
        // ToDO: Indexes should be configured in LED or CTLMGR?
        ledPtr->mRmtCtlIndex = ledPtr->mLocCtlIndex; 
        ledPtr->mRmtDevIndex = ledPtr->mLocDevIndex; 

        ledPtr->mPinNum = pinArray[i]; 
        ledPtr->mVersion = LEDVER;
        ledPtr->mStatus = 99;  // ToDo: Remove this.
        ledPtr->setCtlMgrPtr(mCtlMgrPtr);

        // ESP_LOGI(TAG, "ctlled_configure(): Register Override"); 
        // ledPtr->deviceUnregister_cb(AAT__COMMAND_MESSAGE__COMMAND_NUMBER__RSPSTATUS); // Unregister Default Callback
        // ledPtr->deviceRegister_cb(AAT__COMMAND_MESSAGE__COMMAND_NUMBER__RSPSTATUS, scb); // Register Override Callback.
        ESP_LOGI(TAG, "ledled_configure(): Create Led Name(%s) Pin(%d) Loc(%03d/%03d) Rmt(%03d/%03d)", 
            ledArray[i].c_str(), pinArray[i], 
            ledPtr->mLocCtlIndex, ledPtr->mLocDevIndex, 
            ledPtr->mRmtCtlIndex, ledPtr->mRmtDevIndex
        );
    }

    mCtlMgrPtr->printDevices(); 
    ESP_LOGI(TAG, "ledbut_configure(): Configure Complete... ");
    return(ESP_OK);
}
/*
 * Connect and Loop thru commands. 
 */
esp_err_t CtlLed::ctlled_cmdloop()
{
    ESP_LOGI(TAG, "ctlled_cmdloop(): Initiate connect sequence ... Mac(" MACSTR ")", MAC2STR(mCtlPtr->mMacAddr)); 
    DELAY(1); 
    // vTaskDelay(1000 / portTICK_PERIOD_MS);
    esp_err_t rc = mCtlPtr->reqConnect(); 
    if (rc != ESP_OK) {
        ESP_LOGE(TAG, "ctlled_cmdloop(): Connect Failed: %s", esp_err_to_name(rc)); 
        return rc; 
    }
    // // Connect Message Loop  - 10 Mins
    // // If we don't connect in 10 mins, something is wrong.
    // // Wait for at least one other controller to connect.
    // int i = 0; 
    // for (i=0; i<600; i++) {
    //     vTaskDelay(1000 / portTICK_PERIOD_MS);
    //     // if (mCtlMgrPtr->isConnected()) break; 
    //     if (mCtlMgrPtr->getCtlCount()>1) break;  // Connected to at least one other device.
    // }
    ESP_LOGI(TAG, "ctlled_cmdloop(): Connected. Controllers(%d)", mCtlMgrPtr->getCtlCount()); 
    
    mCtlMgrPtr->printDevices(); 

    std::shared_ptr<Device> devPtr = mCtlMgrPtr->getDevice(PRIMARY_CTL_INDEX); // Get Primary Controller
    std::shared_ptr<Ctl> primaryCtlPtr = dynamic_pointer_cast<Ctl>(devPtr);  
    if (primaryCtlPtr == nullptr) {
        ESP_LOGE(TAG, "ctlled_cmdloop(): Primary CTL is NULL"); 
        return ESP_FAIL;
    } else {
        ESP_LOGI(TAG, "ctlled_cmdloop(): Primary CTL is %s, Loc(%05lu:%03d/%03d) Rmt(%03d/%03d)", 
            primaryCtlPtr->getName().c_str(), primaryCtlPtr->mCtlUid, 
            primaryCtlPtr->mLocCtlIndex, primaryCtlPtr->mLocDevIndex, 
            primaryCtlPtr->mRmtCtlIndex, primaryCtlPtr->mRmtDevIndex
        ); 
    }
    devPtr = mCtlMgrPtr->getDevice(1); // Get Local LED @ 1
    std::shared_ptr<Led> locLedPtr = dynamic_pointer_cast<Led>(devPtr);  
    if (locLedPtr == nullptr) {
        ESP_LOGE(TAG, "ctlled_cmdloop(): Local Led is NULL"); 
        return ESP_FAIL;
    } else {
        ESP_LOGI(TAG, "ctlled_cmdloop(): Local Led is %s, Loc(%d/%d) Rmt(%d/%d)", 
            locLedPtr->getName().c_str(), 
            locLedPtr->mLocCtlIndex, locLedPtr->mLocDevIndex, 
            locLedPtr->mRmtCtlIndex, locLedPtr->mRmtDevIndex
        ); 
    }

    devPtr = mCtlMgrPtr->getDevice(3); // Get Remote Controller @ 3 
    std::shared_ptr<Ctl> remoteCtlPtr = dynamic_pointer_cast<Ctl>(devPtr);  
    if (remoteCtlPtr == nullptr) {
        ESP_LOGE(TAG, "ctlled_cmdloop(): Remote Controller is NULL?"); 
        return ESP_FAIL;
    }    
    ESP_LOGI(TAG, "ctlled_cmdloop(): Get Remote Devices"); 
    remoteCtlPtr->requestDevices(); 
    // Connect Message Loop  - 10 Mins
    for (int i=0; i<10; i++) {
        vTaskDelay(1000 / portTICK_PERIOD_MS);
        if (mCtlMgrPtr->getDeviceCount()>5) break; 
    }
    if (mCtlMgrPtr->getDeviceCount()>5) {
        ESP_LOGI(TAG, "ctlled_cmdloop(): Remote Devices Received: %d", mCtlMgrPtr->getDeviceCount()); 
    } else {
        ESP_LOGE(TAG, "ctlled_cmdloop(): No Remote Devices Found: %d", mCtlMgrPtr->getDeviceCount());
        return ESP_FAIL; 
    }

    DELAY(1); 
    // vTaskDelay(1000 / portTICK_PERIOD_MS);  // Wait a second 
    mCtlMgrPtr->printDevices(); 
    // vTaskDelay(10000 / portTICK_PERIOD_MS);  // Wait a second 
    devPtr = mCtlMgrPtr->getDevice(4); // Get Local LED @ 1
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
    // Bind Local LED to Remote LED to duplicate commands. 
    // Set Default Bind Callback for ALL commands to Default Message Command.
    // mCtlMgrPtr->commandRegisterBind_cb(*locLedPtr, *rmtLedPtr, AAT__COMMAND_MESSAGE__COMMAND_NUMBER__NULL, nullptr); 
    // Set Default Bind Callback for ALL commands to Forward Command.

    mCtlMgrPtr->commandRegisterBind_cb(*locLedPtr, *rmtLedPtr, AAT__COMMAND_MESSAGE__COMMAND_NUMBER__NULL, 
        std::bind(&CtlMgr::cbDefaultBind_Message, mCtlMgrPtr, std::placeholders::_1, std::placeholders::_2)); 
    // aat_ctlmgr_bind_cb_t bcbConfig1 = std::bind(&CtlMgr::cbDefaultBind_Forward, mCtlMgrPtr, std::placeholders::_1, std::placeholders::_2);
    // mCtlMgrPtr->commandRegisterBind_cb(*locLedPtr, *rmtLedPtr, AAT__COMMAND_MESSAGE__COMMAND_NUMBER__CONFIG, 
    //     bcbConfig1); 
    // mCtlMgrPtr->commandRegisterBind_cb(*locLedPtr, *rmtLedPtr, AAT__COMMAND_MESSAGE__COMMAND_NUMBER__CONFIG, 
    //     std::bind(&CtlMgr::cbDefaultBind_Forward, mCtlMgrPtr, std::placeholders::_1, std::placeholders::_2)); 
    mCtlMgrPtr->commandRegisterBind_cb(*locLedPtr, *rmtLedPtr, AAT__COMMAND_MESSAGE__COMMAND_NUMBER__CONFIG, 
        std::bind(&CtlMgr::cbDefaultBind_Forward, mCtlMgrPtr, std::placeholders::_1, std::placeholders::_2)); 
    mCtlMgrPtr->commandRegisterBind_cb(*locLedPtr, *rmtLedPtr, AAT__COMMAND_MESSAGE__COMMAND_NUMBER__GETSTATUS, 
        std::bind(&CtlMgr::cbDefaultBind_Message, mCtlMgrPtr, std::placeholders::_1, std::placeholders::_2));

    ESP_LOGW(TAG, "ctlled_cmdloop(): Send Config - Local/Bound - Start - %s", locLedPtr->getName().c_str()); 
    locLedPtr->ledConfig(); 
    ESP_LOGW(TAG, "ctlled_cmdloop(): Send Config - Local/Bound - End"); 
    // Check Status of Local and Remote LED
    AATCommandMessage__LedData cmdMsgLedData = AAT__COMMAND_MESSAGE__LED_DATA__INIT;
    cmdMsgLedData.ledname = (char *)locLedPtr->getName().c_str();
    cmdMsgLedData.ledpinnum = locLedPtr->mPinNum; 
    cmdMsgLedData.ledversion = locLedPtr->mVersion; 
    cmdMsgLedData.ledactivelevel = false;
    cmdMsgLedData.ledblinktype = BLINK_ON;
    AATCommandMessage cmdMsg = AAT__COMMAND_MESSAGE__INIT;
    cmdMsg.devtype = AAT__COMMAND_MESSAGE__DEVICE_TYPE__LED;
    cmdMsg.command_data_case = AAT__COMMAND_MESSAGE__COMMAND_DATA_LED_DATA;
    cmdMsg.leddata = &cmdMsgLedData; 
    cmdMsg.seqnum = 0; 
    cmdMsg.cmdnum = AAT__COMMAND_MESSAGE__COMMAND_NUMBER__GETSTATUS; 

    ESP_LOGW(TAG, "ctlled_cmdloop(): Send GetStatus - Local/Bound"); 
    locLedPtr->initCommand(cmdMsg);
    mCtlMgrPtr->processCommand(cmdMsg);
        DELAY(1); 

    cmdMsg.cmdnum = AAT__COMMAND_MESSAGE__COMMAND_NUMBER__ON; 
    cmdMsgLedData.ledblinktype = BLINK_ON;
    ESP_LOGW(TAG, "ctlled_cmdloop(): Send ON command - Local/Bound"); 
    locLedPtr->initCommand(cmdMsg);
    mCtlMgrPtr->processCommand(cmdMsg); 
        DELAY(1); 

    cmdMsg.cmdnum = AAT__COMMAND_MESSAGE__COMMAND_NUMBER__OFF; 
    cmdMsgLedData.ledblinktype = BLINK_ON;
    ESP_LOGW(TAG, "ctlled_cmdloop(): Send OFF command - Local/Bound"); 
    locLedPtr->initCommand(cmdMsg);
    mCtlMgrPtr->processCommand(cmdMsg);
        DELAY(1); 

    ESP_LOGI(TAG, "ctlled_cmdloop(): Looping ... (infinate)");
    for (int x = 0; x < 1; x++)  {
        for (int i = BLINK_SLOW; i <= BLINK_FAST; i++) {
            cmdMsg.cmdnum = AAT__COMMAND_MESSAGE__COMMAND_NUMBER__ON; 
            cmdMsgLedData.ledblinktype = i;
            locLedPtr->initCommand(cmdMsg);
            mCtlMgrPtr->processCommand(cmdMsg); 
            ESP_LOGI(TAG, "start blink - 5 Sec: Type: %d", i);
            vTaskDelay(5000 / portTICK_PERIOD_MS);

            cmdMsg.cmdnum = AAT__COMMAND_MESSAGE__COMMAND_NUMBER__OFF; 
            cmdMsgLedData.ledblinktype = i;  // Turn off current blink type.
            locLedPtr->initCommand(cmdMsg);
            mCtlMgrPtr->processCommand(cmdMsg); 
            ESP_LOGI(TAG, "stop blink: 5 Sec: Type:%d", i);
        }
    }
    cmdMsg.cmdnum = AAT__COMMAND_MESSAGE__COMMAND_NUMBER__OFF; 
    cmdMsgLedData.ledblinktype = BLINK_OFF;
    ESP_LOGW(TAG, "ctlled_cmdloop(): Send OFF command - Final"); 
    locLedPtr->initCommand(cmdMsg);
    mCtlMgrPtr->processCommand(cmdMsg); 
        DELAY(1); 
    ESP_LOGW(TAG, "ctlled_cmdloop(): Looping ... (forever"); 
    int i = 0; 
    while(true) {
        vTaskDelay(5000 / portTICK_PERIOD_MS);
        ESP_LOGW(TAG, "ctlled_cmdloop(%d): ...", i++); 
    }
    return(ESP_OK);
}
// =============
// Override Callbacks
// RspStatus 
esp_err_t CtlLed::cbOverrideLoc_RspStatus(AATCommandMessage &cmdMsg) { 
    AATCommandMessage__LedData *cmdMsgLedDataPtr;
    cmdMsgLedDataPtr = cmdMsg.leddata; 

    ESP_LOGI(TAG, "T(??\?):cbOverrideLoc_RspStatus(): LED Get Status Callback: Dev(%s) %ld/%ld", 
        cmdMsgLedDataPtr->ledname, cmdMsgLedDataPtr->ledstatus, cmdMsgLedDataPtr->ledblinktype);
    return ESP_OK;
}
esp_err_t CtlLed::cbOverrideRmt_RspStatus(AATCommandMessage &cmdMsg) { 
    AATCommandMessage__LedData *cmdMsgLedDataPtr;
    cmdMsgLedDataPtr = cmdMsg.leddata; 

    ESP_LOGI(TAG, "T(??\?):cbOverrideLoc_RspStatus(): LED Get Status Callback: Dev(%s) %ld/%ld", 
        cmdMsgLedDataPtr->ledname, cmdMsgLedDataPtr->ledstatus, cmdMsgLedDataPtr->ledblinktype);
    return ESP_OK;
}

}  // namespace aat
#endif // __cpp_exceptions
