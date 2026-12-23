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
#install_name_tool -change /System/Library/Frameworks/OpenGLES.framework/OpenGLES @rpath/libGLESv2.framework/libGLESv2 $BUNDLEPATH/Frameworks/SDL2.framework/SDL2
#install_name_tool -change /System/Library/Frameworks/OpenGLES.framework/OpenGLES @rpath/libGLESv2.framework/libGLESv2 $BUNDLEPATH/Frameworks/libSDL2.0.0.dylib
./fix-load-paths.sh $BUNDLEPATH
cd ..
if [ -e source-engine.ipa ]; then
rm source-engine.ipa
fi
find $BUNDLEPATH -type f -exec file {} + | grep "Mach-O" | cut -d: -f1 | xargs -I {} codesign --sign "Apple Development: youssef_baobaid@icloud.com (CB28VU2L78)" --force --entitlements entitlements.plist "{}"
#codesign --sign "Apple Development: youssef_baobaid@icloud.com (CB28VU2L78)" --force --entitlements entitlements.plist "$BUNDLEPATH"
#codesign --sign "Apple Development: youssef_baobaid@icloud.com (CB28VU2L78)" --force --entitlements entitlements.plist "$BUNDLEPATH/Frameworks/SDL2.framework/SDL2"
#codesign --sign "Apple Development: youssef_baobaid@icloud.com (CB28VU2L78)" --force --entitlements entitlements.plist "$BUNDLEPATH/Frameworks/libGLESv2.framework"
#codesign --sign "Apple Development: youssef_baobaid@icloud.com (CB28VU2L78)" --force --entitlements entitlements.plist "$BUNDLEPATH/Frameworks/libEGL.framework"
zip -r source-engine.ipa Payload