cmake_minimum_required(VERSION 3.10)
project(mimi-chat)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)
find_package(PkgConfig REQUIRED)
pkg_check_modules(TOXCORE REQUIRED toxcore)

add_executable(mimi-chat
    main.cpp
    core/core.cpp
    core/chatid.cpp
    core/conferenceid.cpp
    core/coreav.cpp
    core/corefile.cpp
    core/dhtserver.cpp
    core/icoreconferencemessagesender.cpp
    core/icoreconferencequery.cpp
    core/icorefriendmessagesender.cpp
    core/icoreidhandler.cpp
    core/icoresettings.cpp
    core/idebugsettings.cpp
    core/toxcall.cpp
    core/toxencrypt.cpp
    core/toxfile.cpp
    core/toxfileprogress.cpp
    core/toxid.cpp
    core/toxlogger.cpp
    core/toxoptions.cpp
    core/toxpk.cpp
    core/toxstring.cpp
    model/about/aboutfriend.cpp
    model/about/iaboutfriend.cpp
    model/chat.cpp
    model/chathistory.cpp
    model/chatlogitem.cpp
    model/chatroom/conferenceroom.cpp
    model/chatroom/friendchatroom.cpp
    model/conference.cpp
    model/conferenceinvite.cpp
    model/conferencemessagedispatcher.cpp
    model/debug/debuglogmodel.cpp
    model/debug/debugobjecttreemodel.cpp
    model/dialogs/idialogs.cpp
    model/dialogs/idialogsmanager.cpp
    model/exiftransform.cpp
    model/friend.cpp
    model/friendlist/friendlistmanager.cpp
    model/friendlist/ifriendlistitem.cpp
    model/friendmessagedispatcher.cpp
    model/ibootstraplistgenerator.cpp
    model/imessagedispatcher.cpp
    model/message.cpp
    model/notificationgenerator.cpp
    model/profile/iprofileinfo.cpp
    model/profile/profileinfo.cpp
    model/sessionchatlog.cpp
    model/status.cpp
    widget/chatform.cpp
    widget/genericchatform.cpp
)

target_link_libraries(mimi-chat
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    ${TOXCORE_LIBRARIES}
)

# Add the mimi directory to the include path, so that includes like "src/core/chatid.h" work
target_include_directories(mimi-chat PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_BINARY_DIR}
    ${TOXCORE_INCLUDE_DIRS}
)
