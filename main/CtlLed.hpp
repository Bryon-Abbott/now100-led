#pragma once
#if __cpp_exceptions

#include <string.h>
#include "ctlmgr.hpp"   
#include "led.hpp"   
#include "esp_now.h"

#define LEDVER 2.2
#define CTLVER 4.4

namespace aat {

class CtlLed {
private: 
    // Ctl mCtl = Ctl("CTLLED", CTLVER, 0); 
    // Led mLed001 = Led("LED001", LEDVER);

    std::shared_ptr<Ctl> mCtlPtr    = std::make_shared<Ctl>("CTLLED", CTLVER, 0); 
    // std::shared_ptr<CtlMgr> mCtlMgrPtr = std::make_shared<CtlMgr>(CtlMgr(mCtlPtr));
    std::shared_ptr<CtlMgr> mCtlMgrPtr = std::make_shared<CtlMgr>(mCtlPtr);
    std::shared_ptr<Led> mLedPtr    = std::make_shared<Led>("LED001", LEDVER); 
public: 
    CtlLed(); 
    esp_err_t ctlled_init(); 
    esp_err_t ctlled_cmdloop();
};

} // aat

#endif // __cpp_exceptions