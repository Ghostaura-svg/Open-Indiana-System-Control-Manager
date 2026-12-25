#include "module.h"
namespace Management {
Module packages(){
    const QString pkg="/usr/bin/pkg";
    return {
        {"Installed packages",pkg,{"list","-H"}},
        {"Available packages",pkg,{"list","-aH"}},
        {"Publishers",pkg,{"publisher"}},
        {"Installed details",pkg,{"info"},Package},
        {"Repository details",pkg,{"info","-r"},Package},
        {"Install",pkg,{"install"},Package,true},
        {"Update",pkg,{"update"},Package,true},
        {"Uninstall",pkg,{"uninstall"},Package,true}
    };
}
}
