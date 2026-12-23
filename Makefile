# PREFIX overrides the 'prefix' option of Meson's function project() on 'ninja install'.
PREFIX = ${HOME}/PAV
TOYSTORY_GAIN = 0.23

BUILD_RELEASE = build/release
BUILD_DEBUG   = build/debug
FILE_RELEASE  = ${BUILD_RELEASE}/build.ninja
FILE_DEBUG    = ${BUILD_DEBUG}/build.ninja

.PHONY:	help release debug all clean_release clean_debug clean doc examples

help:
	@echo '----------------------------------------------------------------'
	@echo 'Usage:'
	@echo '  make release       : create "bin-&-lib" of the release version'
	@echo '  make debug         : create "bin-&-lib" of the debug version '
	@echo '  make all           : make debug and release'
	@echo ' '
	@echo '  make clean_release : remove the "release" intermediate files'
	@echo '  make clean_debug   : remove the "debug"   intermediate files'
	@echo '  make clean         : make clean_debug and clean_release'
	@echo ' '
	@echo '  make doc           : generate the documentation of the project'
	@echo '  make examples      : build synth and generate all practice WAVs'
	@echo '----------------------------------------------------------------'

release: ${FILE_RELEASE} ${PREFIX}
	ninja install -C ${BUILD_RELEASE}

${FILE_RELEASE}:
	meson --buildtype=release --prefix=${PREFIX} --libdir=lib ${BUILD_RELEASE}

clean_release:
	\rm -rf ${BUILD_RELEASE}

debug: ${FILE_DEBUG} ${PREFIX}
	ninja install -C ${BUILD_DEBUG}

${FILE_DEBUG}:
	meson --buildtype=debug --prefix=${PREFIX} --libdir=lib ${BUILD_DEBUG}

clean_debug:
	\rm -rf ${BUILD_DEBUG}

all: release debug

clean: clean_release clean_debug

doc: ${PREFIX}
	ninja doc -C ${BUILD_RELEASE}

examples: release
	${PREFIX}/bin/synth work/adsr/generica.orc work/adsr/generica.sco work/adsr/generica.wav
	${PREFIX}/bin/synth work/adsr/percusiva.orc work/adsr/percusiva_larga.sco work/adsr/percusiva_larga.wav
	${PREFIX}/bin/synth work/adsr/percusiva.orc work/adsr/percusiva_corta.sco work/adsr/percusiva_corta.wav
	${PREFIX}/bin/synth work/adsr/plana.orc work/adsr/plana.sco work/adsr/plana.wav
	${PREFIX}/bin/synth -e work/effects/tremolo.fx work/effects/tremolo.orc work/effects/tremolo.sco work/effects/tremolo.wav
	${PREFIX}/bin/synth -e work/effects/vibrato.fx work/effects/vibrato.orc work/effects/vibrato.sco work/effects/vibrato.wav
	${PREFIX}/bin/synth work/doremi/fm_clarinete.orc work/doremi/fm_clarinete.sco work/doremi/clarinete.wav
	${PREFIX}/bin/synth work/doremi/fm_campana.orc work/doremi/fm_campana.sco work/doremi/campana.wav
	${PREFIX}/bin/synth work/doremi/fm_vibrato.orc work/doremi/fm_vibrato.sco work/doremi/vibrato_fm.wav
	${PREFIX}/bin/synth --gain ${TOYSTORY_GAIN} work/music/toystory.orc samples/ToyStory_A_Friend_in_me.sco work/music/toystory.wav

$(PREFIX):
	mkdir -p ${PREFIX}/bin
