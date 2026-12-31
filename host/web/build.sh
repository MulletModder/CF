# runs inside the emscripten/emsdk image with the project at /src: makes build/CounterForce-partner.html
set -e; cd /src; mkdir -p build; emcc -O2 -w -DNETSTATS -Ihost/web host/partner.c src/game.c src/net.c src/look.c -lm -sASYNCIFY -sASYNCIFY_STACK_SIZE=65536 -sSTACK_SIZE=1048576 -sINITIAL_MEMORY=33554432 -sSINGLE_FILE -sENVIRONMENT=worker -sEXPORTED_RUNTIME_METHODS=ccall,HEAPU8 --pre-js host/web/worker.js -o build/partner_web.js
python3 -c "
p=open('host/web/page.html').read(); w=open('build/partner_web.js').read().replace('</script','<\\\\/script'); open('build/CounterForce-partner.html','w').write(p.replace('@@WORKER@@',w))"
