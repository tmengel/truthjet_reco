AUTOMAKE_OPTIONS = foreign

AM_CPPFLAGS = \
  -I$(includedir) \
  -isystem$(OFFLINE_MAIN)/include \
  -isystem$(ROOTSYS)/include

AM_LDFLAGS = \
  -L$(libdir) \
  -L$(OFFLINE_MAIN)/lib \
  -L$(OFFLINE_MAIN)/lib64 \
  -L$(ROOTSYS)/lib

pkginclude_HEADERS = \
  TruthJetFixer.h

lib_LTLIBRARIES = \
  libtruthjetfixer.la

libtruthjetfixer_la_SOURCES = \
  TruthJetFixer.cc

libtruthjetfixer_la_LIBADD = \
  -lfun4all \
  -lphool \
  -lSubsysReco \
  -ljetbase \
  -ljetbase_io \
  -lg4testbench \
  -lphhepmc_io \
  -lHepMC \
  -lfastjet

noinst_PROGRAMS = \
  testexternals

testexternals_SOURCES = testexternals.cc
testexternals_LDADD = libtruthjetfixer.la

testexternals.cc:
	echo "//*** this is a generated file. Do not commit, do not edit" > $@
	echo "int main()" >> $@
	echo "{" >> $@
	echo "  return 0;" >> $@
	echo "}" >> $@

clean-local:
	rm -f $(BUILT_SOURCES)
