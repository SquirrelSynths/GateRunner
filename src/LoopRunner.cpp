// LoopRunner — variable-length looper by SquirrelSynths (Dec 31, 2026)
// First REC pass sets loop length (press REC again to close the loop and
// play). LENGTH knob trims playback to a fraction of the recorded loop.
// If CLOCK is patched, REC start/stop quantize to the next clock edge.
// OVERDUB layers input over the loop with FEEDBACK decay. Mono.
#include "plugin.hpp"
#include <vector>

struct LoopRunner : Module {
    enum ParamId { REC_PARAM, PLAY_PARAM, OVERDUB_PARAM, CLEAR_PARAM,
                   LENGTH_PARAM, MIX_PARAM, FEEDBACK_PARAM, LEVEL_PARAM, PARAMS_LEN };
    enum InputId { AUDIO_INPUT, CLOCK_INPUT, REC_TRIG_INPUT, CLEAR_TRIG_INPUT, INPUTS_LEN };
    enum OutputId { AUDIO_OUTPUT, EOC_OUTPUT, OUTPUTS_LEN };
    enum LightId { REC_LIGHT, PLAY_LIGHT, OVERDUB_LIGHT, LIGHTS_LEN };

    static const int MAX_SECONDS = 32;
    std::vector<float> buffer;
    int loopLen = 0;          // recorded samples
    double pos = 0.0;         // play/record position in samples
    float recSampleRate = 48000.f;
    bool recording = false, playing = false, hasLoop = false;
    bool recArmed = false, stopArmed = false;
    bool prevRec = false, prevPlay = false;
    float eocTimer = 0.f;
    dsp::SchmittTrigger clockTrig, recTrig, clearTrig, clearBtn;

    LoopRunner() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        configSwitch(REC_PARAM, 0.f, 1.f, 0.f, "Record", {"Off", "On"});
        configSwitch(PLAY_PARAM, 0.f, 1.f, 1.f, "Play", {"Off", "On"});
        configSwitch(OVERDUB_PARAM, 0.f, 1.f, 0.f, "Overdub", {"Off", "On"});
        configButton(CLEAR_PARAM, "Clear loop");
        configParam(LENGTH_PARAM, 0.1f, 1.f, 1.f, "Length", "%", 0.f, 100.f);
        configParam(MIX_PARAM, 0.f, 1.f, 0.5f, "Mix (dry/wet)", "%", 0.f, 100.f);
        configParam(FEEDBACK_PARAM, 0.f, 1.f, 0.8f, "Overdub feedback", "%", 0.f, 100.f);
        configParam(LEVEL_PARAM, 0.f, 1.5f, 1.f, "Level", "%", 0.f, 100.f);
        configInput(AUDIO_INPUT, "Audio");
        configInput(CLOCK_INPUT, "Clock (quantizes record start/stop)");
        configInput(REC_TRIG_INPUT, "Record trigger");
        configInput(CLEAR_TRIG_INPUT, "Clear trigger");
        configOutput(AUDIO_OUTPUT, "Audio");
        configOutput(EOC_OUTPUT, "End of loop trigger");
        buffer.assign(MAX_SECONDS * 192000, 0.f);
    }

    void clearLoop() {
        hasLoop = false; recording = false; playing = false;
        loopLen = 0; pos = 0.0; recArmed = stopArmed = false;
        std::fill(buffer.begin(), buffer.end(), 0.f);
    }
    void startRecord(float sr) {
        recording = true; playing = false; hasLoop = false;
        loopLen = 0; pos = 0.0; recSampleRate = sr; recArmed = false;
    }
    void stopRecord() {
        recording = false; stopArmed = false;
        loopLen = (int)pos;
        hasLoop = loopLen > 64;
        pos = 0.0; playing = hasLoop;
    }

    void process(const ProcessArgs& args) override {
        float in = inputs[AUDIO_INPUT].getVoltage();
        bool clocked = inputs[CLOCK_INPUT].isConnected();
        bool clockEdge = clockTrig.process(inputs[CLOCK_INPUT].getVoltage(), 0.1f, 2.f);

        bool rec = params[REC_PARAM].getValue() > 0.5f;
        if (recTrig.process(inputs[REC_TRIG_INPUT].getVoltage(), 0.1f, 2.f))
            rec = !rec, params[REC_PARAM].setValue(rec ? 1.f : 0.f);
        if (rec && !prevRec) { if (clocked) recArmed = true; else startRecord(args.sampleRate); }
        if (!rec && prevRec && recording) { if (clocked) stopArmed = true; else stopRecord(); }
        prevRec = rec;
        if (clockEdge && recArmed) startRecord(args.sampleRate);
        if (clockEdge && stopArmed) stopRecord();

        if (clearBtn.process(params[CLEAR_PARAM].getValue()) ||
            clearTrig.process(inputs[CLEAR_TRIG_INPUT].getVoltage(), 0.1f, 2.f))
            clearLoop();

        bool play = params[PLAY_PARAM].getValue() > 0.5f;
        bool overdub = params[OVERDUB_PARAM].getValue() > 0.5f;
        double rate = recSampleRate / args.sampleRate;
        float wet = 0.f;

        if (recording) {
            if (pos < (double)buffer.size()) buffer[(size_t)pos] = in;
            pos += 1.0;
            if (pos >= (double)buffer.size()) stopRecord();
            wet = in;
        } else if (hasLoop && (play || overdub)) {
            int effLen = std::max(64, (int)(loopLen * params[LENGTH_PARAM].getValue()));
            size_t idx = (size_t)pos % effLen;
            wet = buffer[idx];
            if (overdub)
                buffer[idx] = wet * params[FEEDBACK_PARAM].getValue() + in;
            pos += rate;
            if (pos >= effLen) { pos -= effLen; eocTimer = 0.005f; }
        }
        if (eocTimer > 0.f) eocTimer -= args.sampleTime;
        float mix = params[MIX_PARAM].getValue();
        float out = (in * (1.f - mix) + wet * mix) * params[LEVEL_PARAM].getValue();
        outputs[AUDIO_OUTPUT].setVoltage(clamp(out, -12.f, 12.f));
        outputs[EOC_OUTPUT].setVoltage(eocTimer > 0.f ? 10.f : 0.f);
        lights[REC_LIGHT].setBrightness(recording || recArmed ? 1.f : 0.f);
        lights[PLAY_LIGHT].setBrightness(hasLoop && play && !recording ? 1.f : 0.f);
        lights[OVERDUB_LIGHT].setBrightness(overdub && hasLoop ? 1.f : 0.f);
    }
};

struct LoopRunnerWidget : ModuleWidget {
    LoopRunnerWidget(LoopRunner* module) {
        setModule(module);
        setPanel(createPanel(asset::plugin(pluginInstance, "res/LoopRunner.svg")));
        addScrews(this);
        addParam(createParamCentered<CKSS>(Vec(40, 178), module, LoopRunner::REC_PARAM));
        addParam(createParamCentered<CKSS>(Vec(95, 178), module, LoopRunner::PLAY_PARAM));
        addParam(createParamCentered<CKSS>(Vec(150, 178), module, LoopRunner::OVERDUB_PARAM));
        addParam(createParamCentered<VCVButton>(Vec(205, 178), module, LoopRunner::CLEAR_PARAM));
        addChild(createLightCentered<MediumLight<RedLight>>(Vec(40, 205), module, LoopRunner::REC_LIGHT));
        addChild(createLightCentered<MediumLight<GreenLight>>(Vec(95, 205), module, LoopRunner::PLAY_LIGHT));
        addChild(createLightCentered<MediumLight<YellowLight>>(Vec(150, 205), module, LoopRunner::OVERDUB_LIGHT));
        addParam(createParamCentered<RoundBlackKnob>(Vec(35, 258), module, LoopRunner::LENGTH_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(Vec(85, 258), module, LoopRunner::MIX_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(Vec(135, 258), module, LoopRunner::FEEDBACK_PARAM));
        addParam(createParamCentered<RoundBlackKnob>(Vec(185, 258), module, LoopRunner::LEVEL_PARAM));
        addInput(createInputCentered<PJ301MPort>(Vec(25, 322), module, LoopRunner::AUDIO_INPUT));
        addInput(createInputCentered<PJ301MPort>(Vec(65, 322), module, LoopRunner::CLOCK_INPUT));
        addInput(createInputCentered<PJ301MPort>(Vec(105, 322), module, LoopRunner::REC_TRIG_INPUT));
        addInput(createInputCentered<PJ301MPort>(Vec(145, 322), module, LoopRunner::CLEAR_TRIG_INPUT));
        addOutput(createOutputCentered<PJ301MPort>(Vec(185, 322), module, LoopRunner::AUDIO_OUTPUT));
        addOutput(createOutputCentered<PJ301MPort>(Vec(220, 322), module, LoopRunner::EOC_OUTPUT));
    }
};

Model* modelLoopRunner = createModel<LoopRunner, LoopRunnerWidget>("LoopRunner");
