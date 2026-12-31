// WildRunners — five imaginative modules by SquirrelSynths (v2.4.0)
// ChaosRunner, AcornRunner, FenceRunner, PurrRunner, BurrowRunner.
#include "plugin.hpp"
#include <vector>
#include <algorithm>

// ---------- shared widget helpers ----------
template <typename M>
static void knob(ModuleWidget* w, float x, float y, M* m, int id, bool big = false) {
    if (big) w->addParam(createParamCentered<RoundLargeBlackKnob>(Vec(x, y), m, id));
    else w->addParam(createParamCentered<RoundBlackKnob>(Vec(x, y), m, id));
}
template <typename M>
static void inPort(ModuleWidget* w, float x, float y, M* m, int id) {
    w->addInput(createInputCentered<PJ301MPort>(Vec(x, y), m, id));
}
template <typename M>
static void outPort(ModuleWidget* w, float x, float y, M* m, int id) {
    w->addOutput(createOutputCentered<PJ301MPort>(Vec(x, y), m, id));
}
template <typename M>
static void sw(ModuleWidget* w, float x, float y, M* m, int id) {
    w->addParam(createParamCentered<CKSS>(Vec(x, y), m, id));
}
static void panelFor(ModuleWidget* w, Module* m, const char* svg) {
    w->setModule(m);
    w->setPanel(createPanel(asset::plugin(pluginInstance, svg)));
    addScrews(w);
}
static float onePole(float& s, float in, float coeff) {
    s += coeff * (in - s);
    return s;
}

// ================= ChaosRunner — Lorenz attractor CV =================
struct ChaosRunner : Module {
    enum ParamId { RATE_PARAM, CHAOS_PARAM, SCALE_PARAM, PARAMS_LEN };
    enum InputId { RESET_INPUT, RATE_CV_INPUT, INPUTS_LEN };
    enum OutputId { X_OUTPUT, Y_OUTPUT, Z_OUTPUT, GATE_OUTPUT, OUTPUTS_LEN };
    enum LightId { LIGHTS_LEN };
    double x = 0.1, y = 0.0, z = 0.0;
    dsp::SchmittTrigger resetTrig;
    ChaosRunner() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        configParam(RATE_PARAM, 0.f, 1.f, 0.35f, "Orbit rate");
        configParam(CHAOS_PARAM, 0.f, 1.f, 0.5f, "Chaos (rho 20-45)");
        configParam(SCALE_PARAM, 0.f, 1.f, 0.6f, "CV scale");
        configInput(RESET_INPUT, "Reset orbit");
        configInput(RATE_CV_INPUT, "Rate CV");
        configOutput(X_OUTPUT, "X CV"); configOutput(Y_OUTPUT, "Y CV");
        configOutput(Z_OUTPUT, "Z CV"); configOutput(GATE_OUTPUT, "Gate (X > 0)");
    }
    void process(const ProcessArgs& args) override {
        if (resetTrig.process(inputs[RESET_INPUT].getVoltage(), 0.1f, 2.f)) { x = 0.1; y = 0; z = 0; }
        float rate = clamp(params[RATE_PARAM].getValue() + inputs[RATE_CV_INPUT].getVoltage() * 0.1f, 0.f, 1.f);
        double rho = 20.0 + 25.0 * params[CHAOS_PARAM].getValue();
        double dt = (0.05 + 4.0 * rate * rate) / args.sampleRate * 60.0;
        // RK-ish Euler in 2 substeps; Lorenz is forgiving at these rates.
        for (int i = 0; i < 2; i++) {
            double dx = 10.0 * (y - x), dy = x * (rho - z) - y, dz = x * y - (8.0 / 3.0) * z;
            x = std::max(-60.0, std::min(60.0, x + dx * dt * 0.5));
            y = std::max(-60.0, std::min(60.0, y + dy * dt * 0.5));
            z = std::max(-10.0, std::min(90.0, z + dz * dt * 0.5));
        }
        float s = params[SCALE_PARAM].getValue() * 0.35f;
        outputs[X_OUTPUT].setVoltage(clamp((float)x * s, -10.f, 10.f));
        outputs[Y_OUTPUT].setVoltage(clamp((float)y * s, -10.f, 10.f));
        outputs[Z_OUTPUT].setVoltage(clamp(((float)z - 25.f) * s, -10.f, 10.f));
        outputs[GATE_OUTPUT].setVoltage(x > 0 ? 10.f : 0.f);
    }
};
struct ChaosRunnerWidget : ModuleWidget {
    ChaosRunnerWidget(ChaosRunner* m) {
        panelFor(this, m, "res/ChaosRunner.svg");
        knob(this, 45, 150, m, ChaosRunner::RATE_PARAM, true);
        knob(this, 120, 150, m, ChaosRunner::CHAOS_PARAM, true);
        knob(this, 195, 150, m, ChaosRunner::SCALE_PARAM, true);
        inPort(this, 70, 240, m, ChaosRunner::RESET_INPUT);
        inPort(this, 170, 240, m, ChaosRunner::RATE_CV_INPUT);
        outPort(this, 35, 330, m, ChaosRunner::X_OUTPUT);
        outPort(this, 90, 330, m, ChaosRunner::Y_OUTPUT);
        outPort(this, 150, 330, m, ChaosRunner::Z_OUTPUT);
        outPort(this, 205, 330, m, ChaosRunner::GATE_OUTPUT);
    }
};
Model* modelChaosRunner = createModel<ChaosRunner, ChaosRunnerWidget>("ChaosRunner");

// ================= AcornRunner — granulator =================
struct AcornRunner : Module {
    enum ParamId { SIZE_PARAM, DENSITY_PARAM, PITCH_PARAM, SCATTER_PARAM, MIX_PARAM, FREEZE_PARAM, PARAMS_LEN };
    enum InputId { IN_INPUT, CLOCK_INPUT, INPUTS_LEN };
    enum OutputId { OUT_OUTPUT, GATE_OUTPUT, OUTPUTS_LEN };
    enum LightId { GRAIN_LIGHT, LIGHTS_LEN };
    static const int BUF = 384000; // 2s at 192k
    std::vector<float> buf;
    int writePos = 0;
    struct Grain { bool active = false; double pos = 0, inc = 1; int age = 0, len = 1000; };
    Grain grains[24];
    float spawnTimer = 0.f, gateTimer = 0.f;
    dsp::SchmittTrigger clockTrig;
    AcornRunner() : buf(BUF, 0.f) {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        configParam(SIZE_PARAM, 0.f, 1.f, 0.4f, "Grain size");
        configParam(DENSITY_PARAM, 0.f, 1.f, 0.4f, "Density");
        configParam(PITCH_PARAM, -12.f, 12.f, 0.f, "Pitch", " st");
        configParam(SCATTER_PARAM, 0.f, 1.f, 0.3f, "Scatter");
        configParam(MIX_PARAM, 0.f, 1.f, 0.7f, "Mix");
        configSwitch(FREEZE_PARAM, 0.f, 1.f, 0.f, "Freeze buffer", {"Off", "Frozen"});
        configInput(IN_INPUT, "Audio in"); configInput(CLOCK_INPUT, "Grain clock");
        configOutput(OUT_OUTPUT, "Out"); configOutput(GATE_OUTPUT, "Grain gate");
    }
    void spawn(const ProcessArgs& args) {
        for (auto& g : grains) if (!g.active) {
            float sizeMs = 10.f + 490.f * params[SIZE_PARAM].getValue() * params[SIZE_PARAM].getValue();
            g.len = std::max(64, (int)(sizeMs * 0.001f * args.sampleRate));
            float scatter = params[SCATTER_PARAM].getValue();
            double back = (0.05 + random::uniform() * scatter * 1.5) * args.sampleRate;
            g.pos = writePos - back;
            g.inc = std::pow(2.0, params[PITCH_PARAM].getValue() / 12.0);
            g.age = 0; g.active = true;
            gateTimer = 0.01f;
            return;
        }
    }
    void process(const ProcessArgs& args) override {
        float in = inputs[IN_INPUT].getVoltage();
        if (params[FREEZE_PARAM].getValue() < 0.5f) {
            buf[writePos] = in;
            writePos = (writePos + 1) % BUF;
        }
        bool clocked = inputs[CLOCK_INPUT].isConnected();
        if (clocked) {
            if (clockTrig.process(inputs[CLOCK_INPUT].getVoltage(), 0.1f, 2.f)) spawn(args);
        } else {
            spawnTimer -= args.sampleTime;
            if (spawnTimer <= 0.f) {
                spawn(args);
                float density = 1.f + 59.f * params[DENSITY_PARAM].getValue() * params[DENSITY_PARAM].getValue();
                spawnTimer = 1.f / density;
            }
        }
        float wet = 0.f; int active = 0;
        for (auto& g : grains) if (g.active) {
            active++;
            double p = std::fmod(g.pos, (double)BUF); if (p < 0) p += BUF;
            int i0 = (int)p, i1 = (i0 + 1) % BUF;
            float frac = (float)(p - i0);
            float env = 0.5f - 0.5f * std::cos(2.f * (float)M_PI * g.age / g.len);
            wet += (buf[i0] * (1 - frac) + buf[i1] * frac) * env;
            g.pos += g.inc;
            if (++g.age >= g.len) g.active = false;
        }
        wet *= 0.35f;
        float mix = params[MIX_PARAM].getValue();
        outputs[OUT_OUTPUT].setVoltage(clamp(in * (1 - mix) + wet * mix, -12.f, 12.f));
        gateTimer -= args.sampleTime;
        outputs[GATE_OUTPUT].setVoltage(gateTimer > 0 ? 10.f : 0.f);
        lights[GRAIN_LIGHT].setBrightness(clamp(active / 12.f, 0.f, 1.f));
    }
};
struct AcornRunnerWidget : ModuleWidget {
    AcornRunnerWidget(AcornRunner* m) {
        panelFor(this, m, "res/AcornRunner.svg");
        knob(this, 50, 150, m, AcornRunner::SIZE_PARAM, true);
        knob(this, 135, 150, m, AcornRunner::DENSITY_PARAM, true);
        knob(this, 220, 150, m, AcornRunner::PITCH_PARAM, true);
        knob(this, 50, 240, m, AcornRunner::SCATTER_PARAM);
        knob(this, 135, 240, m, AcornRunner::MIX_PARAM);
        sw(this, 220, 240, m, AcornRunner::FREEZE_PARAM);
        addChild(createLightCentered<MediumLight<YellowLight>>(Vec(135, 195), m, AcornRunner::GRAIN_LIGHT));
        inPort(this, 45, 330, m, AcornRunner::IN_INPUT);
        inPort(this, 115, 330, m, AcornRunner::CLOCK_INPUT);
        outPort(this, 185, 330, m, AcornRunner::OUT_OUTPUT);
        outPort(this, 240, 330, m, AcornRunner::GATE_OUTPUT);
    }
};
Model* modelAcornRunner = createModel<AcornRunner, AcornRunnerWidget>("AcornRunner");

// ================= FenceRunner — arpeggiator =================
struct FenceRunner : Module {
    enum ParamId { PATTERN_PARAM, OCTAVE_PARAM, SCALE_PARAM, GATE_PARAM, PARAMS_LEN };
    enum InputId { CLOCK_INPUT, ROOT_INPUT, RESET_INPUT, INPUTS_LEN };
    enum OutputId { CV_OUTPUT, GATE_OUTPUT, OUTPUTS_LEN };
    enum LightId { STEP_LIGHT, LIGHTS_LEN };
    int step = 0, dir = 1;
    float gateTimer = 0.f, cv = 0.f;
    dsp::SchmittTrigger clockTrig, resetTrig;
    FenceRunner() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        configSwitch(PATTERN_PARAM, 0.f, 3.f, 0.f, "Pattern", {"Up", "Down", "Up/Down", "Scamper (random)"});
        configParam(OCTAVE_PARAM, 1.f, 3.f, 2.f, "Octaves");
        configSwitch(SCALE_PARAM, 0.f, 2.f, 0.f, "Scale", {"Major", "Minor", "Pentatonic"});
        configParam(GATE_PARAM, 0.05f, 1.f, 0.5f, "Gate length");
        configInput(CLOCK_INPUT, "Clock"); configInput(ROOT_INPUT, "Root V/Oct");
        configInput(RESET_INPUT, "Reset");
        configOutput(CV_OUTPUT, "Note CV"); configOutput(GATE_OUTPUT, "Gate");
        getParamQuantity(OCTAVE_PARAM)->snapEnabled = true;
    }
    void process(const ProcessArgs& args) override {
        static const int scales[3][7] = {{0,2,4,5,7,9,11},{0,2,3,5,7,8,10},{0,2,4,7,9,12,14}};
        static const int lens[3] = {7, 7, 5};
        int si = clamp((int)std::round(params[SCALE_PARAM].getValue()), 0, 2);
        int total = lens[si] * clamp((int)std::round(params[OCTAVE_PARAM].getValue()), 1, 3);
        if (resetTrig.process(inputs[RESET_INPUT].getVoltage(), 0.1f, 2.f)) { step = 0; dir = 1; }
        if (clockTrig.process(inputs[CLOCK_INPUT].getVoltage(), 0.1f, 2.f)) {
            int pat = clamp((int)std::round(params[PATTERN_PARAM].getValue()), 0, 3);
            if (pat == 0) step = (step + 1) % total;
            else if (pat == 1) step = (step - 1 + total) % total;
            else if (pat == 2) { step += dir; if (step >= total - 1 || step <= 0) dir = -dir; step = clamp(step, 0, total - 1); }
            else step = (int)(random::uniform() * total) % total;
            int note = scales[si][step % lens[si]] + 12 * (step / lens[si]);
            cv = inputs[ROOT_INPUT].getVoltage() + note / 12.f;
            gateTimer = 0.02f + 0.28f * params[GATE_PARAM].getValue();
        }
        gateTimer -= args.sampleTime;
        outputs[CV_OUTPUT].setVoltage(cv);
        outputs[GATE_OUTPUT].setVoltage(gateTimer > 0 ? 10.f : 0.f);
        lights[STEP_LIGHT].setBrightness(gateTimer > 0 ? 1.f : 0.f);
    }
};
struct FenceRunnerWidget : ModuleWidget {
    FenceRunnerWidget(FenceRunner* m) {
        panelFor(this, m, "res/FenceRunner.svg");
        knob(this, 45, 150, m, FenceRunner::PATTERN_PARAM, true);
        knob(this, 120, 150, m, FenceRunner::OCTAVE_PARAM, true);
        knob(this, 195, 150, m, FenceRunner::SCALE_PARAM, true);
        knob(this, 70, 240, m, FenceRunner::GATE_PARAM);
        addChild(createLightCentered<MediumLight<GreenLight>>(Vec(170, 240), m, FenceRunner::STEP_LIGHT));
        inPort(this, 35, 330, m, FenceRunner::CLOCK_INPUT);
        inPort(this, 85, 330, m, FenceRunner::ROOT_INPUT);
        inPort(this, 135, 330, m, FenceRunner::RESET_INPUT);
        outPort(this, 185, 330, m, FenceRunner::CV_OUTPUT);
        outPort(this, 220, 330, m, FenceRunner::GATE_OUTPUT);
    }
};
Model* modelFenceRunner = createModel<FenceRunner, FenceRunnerWidget>("FenceRunner");

// ================= PurrRunner — cat purr oscillator =================
struct PurrRunner : Module {
    enum ParamId { PITCH_PARAM, PURR_PARAM, DEPTH_PARAM, TONE_PARAM, LEVEL_PARAM, PARAMS_LEN };
    enum InputId { VOCT_INPUT, GATE_INPUT, INPUTS_LEN };
    enum OutputId { OUT_OUTPUT, SUB_OUTPUT, OUTPUTS_LEN };
    enum LightId { PURR_LIGHT, LIGHTS_LEN };
    double phase = 0, amPhase = 0;
    float filt = 0.f, env = 0.f;
    PurrRunner() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        configParam(PITCH_PARAM, -1.f, 1.f, 0.f, "Pitch", " oct");
        configParam(PURR_PARAM, 10.f, 40.f, 25.f, "Purr rate", " Hz");
        configParam(DEPTH_PARAM, 0.f, 1.f, 0.8f, "Purr depth");
        configParam(TONE_PARAM, 0.f, 1.f, 0.5f, "Tone");
        configParam(LEVEL_PARAM, 0.f, 1.f, 0.7f, "Level");
        configInput(VOCT_INPUT, "V/Oct"); configInput(GATE_INPUT, "Purr gate (unpatched = always)");
        configOutput(OUT_OUTPUT, "Purr out"); configOutput(SUB_OUTPUT, "Sub sine out");
    }
    void process(const ProcessArgs& args) override {
        float freq = 32.f * std::pow(2.f, params[PITCH_PARAM].getValue() + inputs[VOCT_INPUT].getVoltage());
        phase += freq / args.sampleRate; if (phase >= 1) phase -= 1;
        amPhase += params[PURR_PARAM].getValue() / args.sampleRate; if (amPhase >= 1) amPhase -= 1;
        float am = 0.5f - 0.5f * std::cos(2.f * (float)M_PI * (float)amPhase);
        am = std::pow(am, 1.5f); // throaty pulse, not a plain tremolo
        float depth = params[DEPTH_PARAM].getValue();
        float gain = (1.f - depth) + depth * am;
        double p = 2.0 * M_PI * phase;
        float raw = (float)(std::sin(p) + 0.55 * std::sin(2 * p) + 0.3 * std::sin(3 * p) + 0.15 * std::sin(5 * p));
        float coeff = 0.02f + 0.5f * params[TONE_PARAM].getValue() * params[TONE_PARAM].getValue();
        float shaped = onePole(filt, raw, clamp(coeff, 0.001f, 1.f));
        float target = (!inputs[GATE_INPUT].isConnected() || inputs[GATE_INPUT].getVoltage() > 2.f) ? 1.f : 0.f;
        env += (target - env) * (target > env ? 0.0005f : 0.0002f) * (48000.f / args.sampleRate);
        float level = params[LEVEL_PARAM].getValue() * env;
        outputs[OUT_OUTPUT].setVoltage(clamp(shaped * gain * level * 4.f, -10.f, 10.f));
        outputs[SUB_OUTPUT].setVoltage((float)std::sin(p) * gain * level * 5.f);
        lights[PURR_LIGHT].setBrightness(am * env);
    }
};
struct PurrRunnerWidget : ModuleWidget {
    PurrRunnerWidget(PurrRunner* m) {
        panelFor(this, m, "res/PurrRunner.svg");
        knob(this, 45, 150, m, PurrRunner::PITCH_PARAM, true);
        knob(this, 120, 150, m, PurrRunner::PURR_PARAM, true);
        knob(this, 195, 150, m, PurrRunner::DEPTH_PARAM, true);
        knob(this, 70, 240, m, PurrRunner::TONE_PARAM);
        knob(this, 170, 240, m, PurrRunner::LEVEL_PARAM);
        addChild(createLightCentered<MediumLight<YellowLight>>(Vec(120, 200), m, PurrRunner::PURR_LIGHT));
        inPort(this, 45, 330, m, PurrRunner::VOCT_INPUT);
        inPort(this, 105, 330, m, PurrRunner::GATE_INPUT);
        outPort(this, 165, 330, m, PurrRunner::OUT_OUTPUT);
        outPort(this, 215, 330, m, PurrRunner::SUB_OUTPUT);
    }
};
Model* modelPurrRunner = createModel<PurrRunner, PurrRunnerWidget>("PurrRunner");

// ================= BurrowRunner — echo burrow delay/reverb =================
struct BurrowRunner : Module {
    enum ParamId { TIME_PARAM, FEEDBACK_PARAM, DAMP_PARAM, MIX_PARAM, PARAMS_LEN };
    enum InputId { IN_INPUT, TIME_CV_INPUT, INPUTS_LEN };
    enum OutputId { L_OUTPUT, R_OUTPUT, OUTPUTS_LEN };
    enum LightId { LIGHTS_LEN };
    static const int BUF = 384000;
    std::vector<float> buf;
    int writePos = 0;
    float dampState = 0.f, ap1 = 0.f, ap2 = 0.f, ap1z = 0.f, ap2z = 0.f;
    BurrowRunner() : buf(BUF, 0.f) {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        configParam(TIME_PARAM, 0.f, 1.f, 0.35f, "Burrow depth (time)");
        configParam(FEEDBACK_PARAM, 0.f, 0.95f, 0.45f, "Feedback");
        configParam(DAMP_PARAM, 0.f, 1.f, 0.4f, "Earth damp");
        configParam(MIX_PARAM, 0.f, 1.f, 0.4f, "Mix");
        configInput(IN_INPUT, "Audio in"); configInput(TIME_CV_INPUT, "Time CV");
        configOutput(L_OUTPUT, "Left out"); configOutput(R_OUTPUT, "Right out");
    }
    float readTap(double delaySamples) {
        double p = std::fmod(writePos - delaySamples, (double)BUF); if (p < 0) p += BUF;
        int i0 = (int)p, i1 = (i0 + 1) % BUF;
        float f = (float)(p - i0);
        return buf[i0] * (1 - f) + buf[i1] * f;
    }
    void process(const ProcessArgs& args) override {
        float in = inputs[IN_INPUT].getVoltage();
        float t = clamp(params[TIME_PARAM].getValue() + inputs[TIME_CV_INPUT].getVoltage() * 0.1f, 0.f, 1.f);
        double delay = (0.02 + 1.48 * t * t) * args.sampleRate;
        float wetL = readTap(delay);
        float wetR = readTap(delay * 0.75);
        float dampCoeff = 0.9f - 0.85f * params[DAMP_PARAM].getValue();
        float fb = onePole(dampState, (wetL + wetR) * 0.5f, clamp(dampCoeff, 0.02f, 1.f));
        // two allpass diffusers smear repeats into burrow air
        float a1 = -0.5f * fb + ap1z + 0.5f * ap1; ap1z = fb; ap1 = a1;
        float a2 = -0.5f * a1 + ap2z + 0.5f * ap2; ap2z = a1; ap2 = a2;
        buf[writePos] = clamp(in + a2 * params[FEEDBACK_PARAM].getValue(), -12.f, 12.f);
        writePos = (writePos + 1) % BUF;
        float mix = params[MIX_PARAM].getValue();
        outputs[L_OUTPUT].setVoltage(clamp(in * (1 - mix) + wetL * mix, -12.f, 12.f));
        outputs[R_OUTPUT].setVoltage(clamp(in * (1 - mix) + wetR * mix, -12.f, 12.f));
    }
};
struct BurrowRunnerWidget : ModuleWidget {
    BurrowRunnerWidget(BurrowRunner* m) {
        panelFor(this, m, "res/BurrowRunner.svg");
        knob(this, 50, 150, m, BurrowRunner::TIME_PARAM, true);
        knob(this, 135, 150, m, BurrowRunner::FEEDBACK_PARAM, true);
        knob(this, 220, 150, m, BurrowRunner::DAMP_PARAM, true);
        knob(this, 135, 240, m, BurrowRunner::MIX_PARAM, true);
        inPort(this, 50, 330, m, BurrowRunner::IN_INPUT);
        inPort(this, 115, 330, m, BurrowRunner::TIME_CV_INPUT);
        outPort(this, 185, 330, m, BurrowRunner::L_OUTPUT);
        outPort(this, 240, 330, m, BurrowRunner::R_OUTPUT);
    }
};
Model* modelBurrowRunner = createModel<BurrowRunner, BurrowRunnerWidget>("BurrowRunner");
