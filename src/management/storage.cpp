#include "module.h"
namespace Management {
Module storage(){
    const QString pool="/usr/sbin/zpool",fs="/usr/sbin/zfs";
    return {
        {"Mounted filesystems","/usr/bin/df",{"-k"}},
        {"Disk devices and capacity","/usr/bin/iostat",{"-En"}},
        {"Pool usage and health",pool,{"list","-o","name,size,allocated,free,capacity,health"}},
        {"Pool devices and errors",pool,{"status"}},
        {"Datasets",fs,{"list","-o","name,used,avail,refer,mountpoint"}},
        {"Snapshots",fs,{"list","-t","snapshot","-o","name,used,refer,creation"}},
        {"Dataset properties",fs,{"get","-r","compression,quota,reservation,readonly,mounted,mountpoint"}}
    };
}
}
