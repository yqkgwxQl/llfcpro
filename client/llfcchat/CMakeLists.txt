cmake_minimum_required(VERSION 3.19)
project(llfcchat LANGUAGES CXX)

# Qt 路径来自仓库根 cmake/LlfcDeps.cmake：
#   环境变量 LLFC_QT_ROOT 优先 → 未设置则回落本机默认路径（存在才用）
# 这里只在命令行没给 -DCMAKE_PREFIX_PATH 时才补上，不覆盖用户传的值。
include(${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/LlfcDeps.cmake)
if(NOT CMAKE_PREFIX_PATH AND LLFC_QT_ROOT)
    list(APPEND CMAKE_PREFIX_PATH "${LLFC_QT_ROOT}")
endif()
message(STATUS "[llfc] Qt prefix : ${CMAKE_PREFIX_PATH}")

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Network Sql)

qt_standard_project_setup()
set (CMAKE_AUTORCC ON)
if(MINGW)
    set(EXE_WIN32 "")
else()
    set(EXE_WIN32 WIN32)
endif()

qt_add_executable(llfcchat
    ${EXE_WIN32} MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    rc.qrc
    logindialog.h logindialog.cpp logindialog.ui
    registerdialog.h registerdialog.cpp registerdialog.ui
    global.h
    global.cpp
    singleton.h
    httpmgr.h httpmgr.cpp
    timerbtn.h timerbtn.cpp
    clickedlabel.h clickedlabel.cpp
    resetdialog.h resetdialog.cpp resetdialog.ui
    tcpmgr.h tcpmgr.cpp
    usermgr.h usermgr.cpp
    chatdialog.h chatdialog.cpp chatdialog.ui
    clickedbtn.h clickedbtn.cpp
    customizeedit.h customizeedit.cpp
    chatuserlist.h chatuserlist.cpp
    chatuserwid.h chatuserwid.cpp chatuserwid.ui
    listitembase.h listitembase.cpp
    loadingdialog.h loadingdialog.cpp loadingdialog.ui
    chatpage.h chatpage.cpp chatpage.ui
    chatview.h chatview.cpp
    chatitembase.h chatitembase.cpp
    bubbleframe.h bubbleframe.cpp
    textbubble.h textbubble.cpp
    picturebubble.h picturebubble.cpp
    messagetextedit.h messagetextedit.cpp
    statewidget.h statewidget.cpp
    searchlist.h searchlist.cpp
    userdata.h userdata.cpp
    adduseritem.h adduseritem.cpp adduseritem.ui
    findsuccessdlg.h findsuccessdlg.cpp findsuccessdlg.ui
    applyfriend.h applyfriend.cpp applyfriend.ui
    clickedoncelabel.h clickedoncelabel.cpp
    friendlabel.h friendlabel.cpp friendlabel.ui
    contactuserlist.h contactuserlist.cpp
    conuseritem.h conuseritem.cpp conuseritem.ui
    grouptipitem.h grouptipitem.cpp grouptipitem.ui
    applyfriendpage.h applyfriendpage.cpp applyfriendpage.ui
    applyfrienditem.h applyfrienditem.cpp applyfrienditem.ui
    applyfriendlist.h applyfriendlist.cpp
    findfaildlg.h findfaildlg.cpp findfaildlg.ui
    logger.h logger.cpp
    authenfriend.h authenfriend.cpp authenfriend.ui
    findhasfrienddlg.h findhasfrienddlg.cpp findhasfrienddlg.ui
    chatlocaldb.h chatlocaldb.cpp

    theme/ThemeManager.h
    theme/ThemeManager.cpp
    theme/backgroundwid.h theme/backgroundwid.cpp
    theme/ThemeTokens.h
    setting/settingdlg.h setting/settingdlg.cpp setting/settingdlg.ui
    setting/accountandstoragepage.h setting/accountandstoragepage.cpp setting/accountandstoragepage.ui
    setting/generalpage.h setting/generalpage.cpp setting/generalpage.ui
    setting/shortcutspage.h setting/shortcutspage.cpp setting/shortcutspage.ui



    setting/aboutllfcchatpage.h setting/aboutllfcchatpage.cpp setting/aboutllfcchatpage.ui
    setting/toggleswitch.h setting/toggleswitch.cpp
    setting/pillcombo.h setting/pillcombo.cpp
    setting/settingbarlistitem.h setting/settingbarlistitem.cpp setting/settingbarlistitem.ui

    general/clickablewidget.h general/clickablewidget.cpp
    general/icontextcard.h general/icontextcard.cpp general/icontextcard.ui
    general/icontext2card.h general/icontext2card.cpp general/icontext2card.ui
    setting/themepage.h setting/themepage.cpp setting/themepage.ui
    setting/notificationspage.h setting/notificationspage.cpp setting/notificationspage.ui
    setting/pluginpage.h setting/pluginpage.cpp setting/pluginpage.ui
    setting/theme_page/backgroundpage.h setting/theme_page/backgroundpage.cpp setting/theme_page/backgroundpage.ui
    general/sliderwid.h general/sliderwid.cpp general/sliderwid.ui
    setting/theme_page/wallpaperpreview.h setting/theme_page/wallpaperpreview.cpp
    general/transparentscrollarea.h general/transparentscrollarea.cpp
    general/ringslider.h general/ringslider.cpp
    general/clickablelabel.h general/clickablelabel.cpp
    setting/theme_page/interfacepage.h setting/theme_page/interfacepage.cpp setting/theme_page/interfacepage.ui
    setting/theme_page/ctralphaandblurwid.h setting/theme_page/ctralphaandblurwid.cpp setting/theme_page/ctralphaandblurwid.ui
    setting/theme_page/ctr2opacityandblurwid.h setting/theme_page/ctr2opacityandblurwid.cpp setting/theme_page/ctr2opacityandblurwid.ui
    setting/theme_page/colorpage.h setting/theme_page/colorpage.cpp setting/theme_page/colorpage.ui
    setting/theme_page/colororb.h setting/theme_page/colororb.cpp
    setting/theme_page/wallpapercolors.h setting/theme_page/wallpapercolors.cpp
    setting/theme_page/wallpaperpickerdialog.h setting/theme_page/wallpaperpickerdialog.cpp setting/theme_page/wallpaperpickerdialog.ui




)

# 非 void 函数漏写 return 属于 UB（-O2 下表现为「随机崩溃」），升级为编译错误。
# 与服务端 ChatServer 的同类配置保持一致（见 AGENTS.md 第三节）。
target_compile_options(llfcchat PRIVATE -Werror=return-type)

target_link_libraries(llfcchat
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Network
        Qt::Sql
)

target_include_directories(llfcchat PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/setting    # 自定义控件头文件（toggleswitch.h / pillcombo.h）
    ${CMAKE_CURRENT_SOURCE_DIR}/general    # icontextcard.h / icontext2card.h
    ${CMAKE_CURRENT_SOURCE_DIR}/setting/theme_page)  # backgroundpage.h（themepage.ui 提升控件）

# ========== 构建后自动拷贝 config.ini ==========
if(EXISTS "${CMAKE_SOURCE_DIR}/config.ini")
    add_custom_command(TARGET llfcchat POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_SOURCE_DIR}/config.ini"
            "$<TARGET_FILE_DIR:llfcchat>/"
        COMMENT "Copying config.ini to output directory..."
    )
else()
    message(WARNING "未找到 config.ini，已跳过复制；请复制 config.ini.example 为 config.ini 后重新构建。")
endif()

# ========== 构建后自动拷贝 static 目录（头像等静态资源）==========
add_custom_command(TARGET llfcchat POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/static"
        "$<TARGET_FILE_DIR:llfcchat>/static"
    COMMENT "Copying static directory to output directory..."
)

# ========== 新增：安装时也包含 config.ini ==========
install(TARGETS llfcchat
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

# 安装配置文件到 bin 目录
if(EXISTS "${CMAKE_SOURCE_DIR}/config.ini")
    install(FILES "${CMAKE_SOURCE_DIR}/config.ini"
        DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()

qt_generate_deploy_app_script(
    TARGET llfcchat
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
# install(TARGETS llfcchat
#     BUNDLE  DESTINATION .
#     RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
#     LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
# )

# qt_generate_deploy_app_script(
#     TARGET llfcchat
#     TARGET llfcchat
#     OUTPUT_SCRIPT deploy_script
#     NO_UNSUPPORTED_PLATFORM_ERROR
# )
install(SCRIPT ${deploy_script})
