#pragma once
#if __cpp_exceptions

#include <string.h>
#include <esp_random.h>

#include "ctlmgr.hpp"   
#include "led.hpp"   
#include "esp_now.h"

// #define LEDVER 2.2
// #define CTLVER 4.4

#ifndef CONFIG_AATCTL_NAME
#define CONFIG_AATCTL_NAME="CTLXXX"
#endif

#ifdef CONFIG_AATCTL_LED_COUNT
    #define LEDCOUNT CONFIG_AATCTL_LED_COUNT
#else 
    #define LEDCOUNT 0
#endif

#if LEDCOUNT == 0
    #define LEDARRAY {  }
    #define PINARRAY {  }
#elif LEDCOUNT == 1
    #define LEDARRAY { CONFIG_AATCTL_LED1_NAME  }
    #define PINARRAY { CONFIG_AATCTL_LED1_PIN }
#elif LEDCOUNT == 2
    #define LEDARRAY { CONFIG_AATCTL_LED1_NAME, CONFIG_AATCTL_LED2_NAME }
    #define PINARRAY { CONFIG_AATCTL_LED1_PIN, CONFIG_AATCTL_LED2_PIN }
#elif LEDCOUNT == 3
    #define LEDARRAY { CONFIG_AATCTL_LED1_NAME, CONFIG_AATCTL_LED2_NAME, CONFIG_AATCTL_LED3_NAME }
    #define PINARRAY { CONFIG_AATCTL_LED1_PIN, CONFIG_AATCTL_LED2_PIN, CONFIG_AATCTL_LED3_PIN }
#endif
namespace aat {

class CtlLed {
private: 
    // Ctl mCtl = Ctl("CTLLED", CTLVER, 0); 
    // Led mLed001 = Led("LED001", LEDVER);

    // std::shared_ptr<Ctl> mCtlPtr    = std::make_shared<Ctl>("CTLLED", esp_random(), CTLVER, 0); 
    std::shared_ptr<Ctl> mCtlPtr    = std::make_shared<Ctl>(CONFIG_AATCTL_NAME, 22222, CTLVER, 0); 
    std::shared_ptr<CtlMgr> mCtlMgrPtr = std::make_shared<CtlMgr>(mCtlPtr);
    // std::shared_ptr<CtlMgr> mCtlMgrPtr = std::make_shared<CtlMgr>(CtlMgr(mCtlPtr));
    // std::shared_ptr<Led> mLedPtr    = std::make_shared<Led>("LED001", LEDVER); 
    esp_err_t cbOverrideLoc_RspStatus(AATCommandMessage &cmdMsg); 
    esp_err_t cbOverrideRmt_RspStatus(AATCommandMessage &cmdMsg); 

public: 
    CtlLed(); 
    esp_err_t ctlled_init(); 
    esp_err_t ctlled_configure(); 

    esp_err_t ctlled_cmdloop();
};

} // aat

#endif // __cpp_exceptions