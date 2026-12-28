build/branding.inc: assets/star.png assets/wordmark.png tools/branding.sh
	bash tools/branding.sh
build/linux/prototype/src/main.o: build/branding.inc

# Prepare the title data before the first compile. Visual checks use smoke-test output.
build/linux/prototype/src/main.o: build/mobile.inc
build/mobile.inc: tools/mobile_art.cpp tools/mobile-art.sh build/buttons.png build/linux/native/title.o build/linux/native/graphics.o build/linux/prototype/src/files.o build/linux/prototype/src/stage.o
	bash tools/mobile-art.sh --generate-only
