CXX ?= g++
# Speed: AVX-512 with full 512-bit vectors (gcc otherwise often prefers 256-bit),
# fast-math for vectorised reductions; NaN/Inf checks kept for the output guard.
CXXFLAGS ?= -O3 -march=native -mprefer-vector-width=512 -ffast-math -fno-finite-math-only \
            -std=c++17 -Wall -Wextra
# Portable reference build (no AVX-512), to check the vector build against.
SCALARFLAGS = -O2 -std=c++17 -Wall -Wextra
LDLIBS = -Wl,--build-id -lasound -lm -pthread -lz

SRCS = $(wildcard src/*.cc)
HDRS = $(wildcard src/*.h)

# puhuja (src/puhuja: a copy of the speech synthesizer's sources, the lead singer's voice; every
# change there is recorded with its motivation in src/puhuja/CHANGES.md). Built apart and only
# when it changes (its largest file is a megabyte), with puhuja's own flags: no -ffast-math,
# which lets glibc swap exp/log/pow in vectorized loops.
PUHUJA_SRCS = $(wildcard src/puhuja/*.cc)
PUHUJA_HDRS = $(wildcard src/puhuja/*.h src/puhuja/*.inc)
PUHUJA_OBJS = $(patsubst src/puhuja/%.cc,build/puhuja/%.o,$(PUHUJA_SRCS))
PUHUJA_FLAGS ?= -O3 -march=native -fno-math-errno -fno-signed-zeros -fno-trapping-math -ffp-contract=off -std=c++17
PUHUJA_LIB = build/libpuhuja.a
.DEFAULT_GOAL := pajupilli

build/puhuja/%.o: src/puhuja/%.cc $(PUHUJA_HDRS) build/puhuja/flags
	$(CXX) $(PUHUJA_FLAGS) -c -o $@ $<

build/puhuja/flags: FORCE
	@mkdir -p build/puhuja; echo '$(CXX) $(PUHUJA_FLAGS)' | cmp -s - $@ || echo '$(CXX) $(PUHUJA_FLAGS)' > $@

$(PUHUJA_LIB): $(PUHUJA_OBJS)
	rm -f $@
	ar rcs $@ $(PUHUJA_OBJS)

# Each source compiled by itself, again only when it or a header it includes has changed (-MMD: build/*/*.d),
# several at once (J jobs unless make is given its own -j). build/*/flags: all again when the flags change.
J ?= 12
ifeq ($(filter -j%,$(MAKEFLAGS))$(filter --jobserver%,$(MAKEFLAGS)),)
MAKEFLAGS += -j$(J)
endif
OBJS = $(patsubst src/%.cc,build/fast/%.o,$(SRCS))
SCALAR_OBJS = $(patsubst src/%.cc,build/scalar/%.o,$(SRCS))

pajupilli: $(OBJS) $(PUHUJA_LIB)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS) $(PUHUJA_LIB) $(LDLIBS)

scalar: pajupilli-scalar

# A trial build beside the usual one, for trying compiler flags: `make trial TRIALFLAGS="-flto=3"`, or a
# profile-guided pair, `make trial TRIALFLAGS="-fprofile-generate -fprofile-update=atomic"`, renders with
# ./pajupilli-trial, then `make trial TRIALFLAGS="-fprofile-use -fprofile-correction"` (the counts lie beside the objects).
TRIAL_OBJS = $(patsubst src/%.cc,build/trial/%.o,$(SRCS))
trial: pajupilli-trial

pajupilli-trial: $(TRIAL_OBJS) $(PUHUJA_LIB)
	$(CXX) $(CXXFLAGS) $(TRIALFLAGS) -o $@ $(TRIAL_OBJS) $(PUHUJA_LIB) $(LDLIBS)

build/trial/%.o: src/%.cc build/trial/flags
	$(CXX) $(CXXFLAGS) $(TRIALFLAGS) -MMD -MP -c -o $@ $<

build/trial/flags: FORCE
	@mkdir -p build/trial; echo '$(CXX) $(CXXFLAGS) $(TRIALFLAGS)' | cmp -s - $@ || echo '$(CXX) $(CXXFLAGS) $(TRIALFLAGS)' > $@

# The seed audit: a build that records which line seeded every random stream drawn from
# (src/seedaudit.cc); tools/seedaudit.py renders a battery with it and lists seeds two lines share.
AUDIT_OBJS = $(patsubst src/%.cc,build/audit/%.o,$(SRCS))
seedaudit: pajupilli-seedaudit

pajupilli-seedaudit: $(AUDIT_OBJS) $(PUHUJA_LIB)
	$(CXX) $(CXXFLAGS) -DPJ_SEED_AUDIT -o $@ $(AUDIT_OBJS) $(PUHUJA_LIB) $(LDLIBS)

build/audit/%.o: src/%.cc build/audit/flags
	$(CXX) $(CXXFLAGS) -DPJ_SEED_AUDIT -MMD -MP -c -o $@ $<

build/audit/flags: FORCE
	@mkdir -p build/audit; echo '$(CXX) $(CXXFLAGS) -DPJ_SEED_AUDIT' | cmp -s - $@ || echo '$(CXX) $(CXXFLAGS) -DPJ_SEED_AUDIT' > $@

pajupilli-scalar: $(SCALAR_OBJS) $(PUHUJA_LIB)
	$(CXX) $(SCALARFLAGS) -o $@ $(SCALAR_OBJS) $(PUHUJA_LIB) $(LDLIBS)

build/fast/%.o: src/%.cc build/fast/flags
	$(CXX) $(CXXFLAGS) -MMD -MP -c -o $@ $<

build/scalar/%.o: src/%.cc build/scalar/flags
	$(CXX) $(SCALARFLAGS) -MMD -MP -c -o $@ $<

build/fast/flags: FORCE
	@mkdir -p build/fast; echo '$(CXX) $(CXXFLAGS)' | cmp -s - $@ || echo '$(CXX) $(CXXFLAGS)' > $@

build/scalar/flags: FORCE
	@mkdir -p build/scalar; echo '$(CXX) $(SCALARFLAGS)' | cmp -s - $@ || echo '$(CXX) $(SCALARFLAGS)' > $@

-include $(OBJS:.o=.d) $(SCALAR_OBJS:.o=.d) $(AUDIT_OBJS:.o=.d) $(TRIAL_OBJS:.o=.d)

# Show that the bore loops use zmm registers.
asm: $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) -S -o - src/bore.cc | grep -c zmm

clean:
	rm -f pajupilli pajupilli-scalar
	rm -rf build/fast build/scalar build/audit
	rm -f pajupilli-seedaudit

# Fast checks (PLAN.md step 1): vectorisation, stability, NaN recovery,
# tuning and registers, scalar parity, real-time margin. Some groups, in parallel:
# make test T='jazz_guitar fx_*' J=4 (tools/test.py -l lists the groups).
test: pajupilli scalar
	python3 -I tools/test.py $(if $(filter command line environment,$(origin J)),-j $(J)) $(T)

# The players practise their slurs and trills again (after a change to an instrument or its
# player): searches the gestures, rewrites src/slur_data.h, rebuilds, checks. Long (an hour or
# more for all). make slurs I='oboe' for one instrument (tools/slurs.py; research/slurs.md).
slurs: pajupilli
	python3 -I tools/slurs.py recalibrate $(I)

.PHONY: scalar seedaudit asm clean test slurs FORCE
