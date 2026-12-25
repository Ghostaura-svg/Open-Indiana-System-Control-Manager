if [ -z "${Qt6_DIR:-}" ]; then
    for prefix in /usr/lib/qt/6.10/lib/amd64/cmake /usr/lib/qt/6*/lib/amd64/cmake; do
        if [ -f "$prefix/Qt6/Qt6Config.cmake" ]; then
            export Qt6_DIR="$prefix/Qt6"
            export CMAKE_PREFIX_PATH="$prefix${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}"
            break
        fi
    done
fi
