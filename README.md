./new_objmgr/build/objmgr --session
./objmgr_client/build/objmgr_client --session --demo

dbus-send --session --print-reply --dest=xyz.openbmc_project.ObjectMapper /xyz/openbmc_project/object_mapper  xyz.openbmc_project.ObjectMapper.GetSubTree string:"/test" int32:0 array:string:"xyz.openbmc_project.Sensor.Value"

dbus-send --session --print-reply --dest=xyz.openbmc_project.ObjectMapper /xyz/openbmc_project/object_mapper  xyz.openbmc_project.ObjectMapper.GetSubTreePaths string:"/test" int32:0 array:string:

dbus-send --session --print-reply --dest=xyz.openbmc_project.ObjectMapper /xyz/openbmc_project/object_mapper  xyz.openbmc_project.ObjectMapper.GetAssociatedSubTree objpath:"/test/objmgr_client/logging/entry1/callout" objpath:"/test" int32:0 array:string:""
