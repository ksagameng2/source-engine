#!/bin/bash
# Automatically fix dylib paths for iOS/macOS bundles

# Define the target directory where frameworks/dylibs live
TARGET_DIR="$1"

if [ -d "$TARGET_DIR" ]; then
    echo "Fixing library paths in: $TARGET_DIR"
    
    # Find all .dylib and framework binaries
    find "$TARGET_DIR" -type f \( -name "*.dylib" -o -perm +111 \) | while read -r LIB; do
        
        # 1. Update the ID of the library itself to use @rpath
        LIB_NAME=$(basename "$LIB")
        install_name_tool -id "@rpath/$LIB_NAME" "$LIB"
        
        # 2. Find and fix all internal references to other libraries
        # This parses 'otool -L' for absolute paths (starting with /)
        otool -L "$LIB" | grep "/" | grep -v "$(basename "$LIB")" | awk '{print $1}' | while read -r DEP; do
            if [[ "$DEP" == /Users/* ]]; then
                DEP_NAME=$(basename "$DEP")
                echo "  Changing $DEP to @rpath/$DEP_NAME in $LIB_NAME"
                install_name_tool -change "$DEP" "@rpath/$DEP_NAME" "$LIB"
            fi
        done
        
        # 3. Resign the library (modifying binaries invalidates signatures)
        if [ -n "$EXPANDED_CODE_SIGN_IDENTITY" ]; then
            codesign --force --sign "$EXPANDED_CODE_SIGN_IDENTITY" "$LIB"
        fi
    done
else
    echo "No Frameworks directory found at $TARGET_DIR"
fi
