cd "${0%/*}"
set -e -u 

export BUNDLEPATH=$(realpath ../Payload/hl2_launcher.app)
if ! install_name_tool -add_rpath @executable_path/Frameworks $BUNDLEPATH/hl2_launcher; then
echo "Already added"
fi
if ! install_name_tool -add_rpath @executable_path $BUNDLEPATH/hl2_launcher; then
echo "Already added"
fi
if ! install_name_tool -change /Users/yossefbaobaid/Desktop/Sources/source-engine/build/tier0/libtier0.dylib @rpath/libtier0.dylib $BUNDLEPATH/hl2_launcher; then
echo "Already changed"
fi

vtool -set-build-version ios 12.0 26.0 -replace -output $BUNDLEPATH/hl2_launcher $BUNDLEPATH/hl2_launcher
./fix-load-paths.sh $BUNDLEPATH

# Rewrite versioned ffmpeg @rpath load names (e.g. libavcodec.63.dylib -> libavcodec.dylib)
# to match the unversioned dylib filenames bundled in the app.
for dylib in "$BUNDLEPATH"/*.dylib; do
    [ -f "$dylib" ] || continue
    otool -L "$dylib" | tail -n +2 | awk '{print $1}' | grep -E '^@rpath/(libav|libsw)[a-z0-9_]*\.[0-9]+\.dylib$' | while read -r dep; do
        [ -n "$dep" ] || continue
        unversioned=$(printf '%s\n' "$dep" | sed -E 's#^(@rpath/(libav|libsw)[a-z0-9_]*)\.[0-9]+\.dylib$#\1.dylib#')
        if [ "$unversioned" != "$dep" ]; then
            echo "  Rewriting $dep -> $unversioned in $(basename "$dylib")"
            install_name_tool -change "$dep" "$unversioned" "$dylib"
        fi
    done || true
done
cd ..
if [ -e source-engine.ipa ]; then
rm source-engine.ipa
fi
codesign --sign - --force --entitlements entitlements.plist "$BUNDLEPATH"
codesign --sign - --force --entitlements entitlements.plist "$BUNDLEPATH/Frameworks/SDL2.framework/SDL2"
zip -r source-engine.ipa Payload