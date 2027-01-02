// SpectralRunner — resizable FFT spectrum + waterfall display (v2.3.0)
// Drag the right edge (or use the WIDTH knob / right-click menu) to resize
// between 12HP and 40HP in whole-HP steps; width is saved with the patch.
// 2048-point FFT, log-frequency display 20 Hz - 20 kHz, audio thru.
// NOTE: heavy-ish display + resizable panel make this the least
// MetaModule-friendly module in the set; desktop-first by design.
#include "plugin.hpp"
#include <atomic>
#include <mutex>

struct SpectralRunner : Module {
    enum ParamId { GAIN_PARAM, FREEZE_PARAM, MODE_PARAM, WIDTH_PARAM, PARAMS_LEN };
    enum InputId { AUDIO_INPUT, INPUTS_LEN };
    enum OutputId { THRU_OUTPUT, OUTPUTS_LEN };
    enum LightId { LIGHTS_LEN };

    static const int FFT_SIZE = 2048;
    static const int BINS = FFT_SIZE / 2;
    static const int WF_BINS = 96;    // log-frequency waterfall columns
    static const int WF_ROWS = 64;    // waterfall history rows

    float ring[FFT_SIZE] = {};
    float window[FFT_SIZE];
    int writePos = 0;
    int sinceFft = 0;
    float sampleRate = 44100.f;

    // Double-buffered spectrum (dB, -120..0), swapped atomically for UI.
    float magDb[2][BINS];
    std::atomic<int> front{0};
    // Waterfall history, newest row at wfHead-1.
    float waterfall[WF_ROWS][WF_BINS];
    int wfHead = 0;
    std::mutex wfMutex;

    SpectralRunner() {
        config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
        configParam(GAIN_PARAM, 0.f, 4.f, 1.f, "Display gain", "x");
        configSwitch(FREEZE_PARAM, 0.f, 1.f, 0.f, "Freeze display", {"Running", "Frozen"});
        configSwitch(MODE_PARAM, 0.f, 2.f, 0.f, "Display mode",
                     {"Spectrum + waterfall", "Spectrum", "Waterfall"});
        configParam(WIDTH_PARAM, 12.f, 40.f, 24.f, "Panel width", " HP");
        paramQuantities[WIDTH_PARAM]->snapEnabled = true;
        configInput(AUDIO_INPUT, "Audio in");
        configOutput(THRU_OUTPUT, "Audio thru");
        for (int i = 0; i < FFT_SIZE; i++)
            window[i] = 0.5f - 0.5f * std::cos(2.f * (float)M_PI * i / (FFT_SIZE - 1));
        for (int b = 0; b < 2; b++)
            for (int i = 0; i < BINS; i++) magDb[b][i] = -120.f;
        for (int r = 0; r < WF_ROWS; r++)
            for (int i = 0; i < WF_BINS; i++) waterfall[r][i] = -120.f;
    }

    void computeFft() {
        static thread_local float re[FFT_SIZE], im[FFT_SIZE];
        for (int i = 0; i < FFT_SIZE; i++) {
            re[i] = ring[(writePos + i) % FFT_SIZE] * window[i];
            im[i] = 0.f;
        }
        // Iterative Cooley-Tukey, bit-reversal permutation.
        for (int i = 1, j = 0; i < FFT_SIZE; i++) {
            int bit = FFT_SIZE >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) { std::swap(re[i], re[j]); std::swap(im[i], im[j]); }
        }
        for (int len = 2; len <= FFT_SIZE; len <<= 1) {
            float ang = -2.f * (float)M_PI / len;
            float wr = std::cos(ang), wi = std::sin(ang);
            for (int i = 0; i < FFT_SIZE; i += len) {
                float cwr = 1.f, cwi = 0.f;
                for (int k = 0; k < len / 2; k++) {
                    int u = i + k, v = u + len / 2;
                    float vr = re[v] * cwr - im[v] * cwi;
                    float vi = re[v] * cwi + im[v] * cwr;
                    re[v] = re[u] - vr; im[v] = im[u] - vi;
                    re[u] += vr;        im[u] += vi;
                    float nwr = cwr * wr - cwi * wi;
                    cwi = cwr * wi + cwi * wr;
                    cwr = nwr;
                }
            }
        }
        int back = 1 - front.load();
        float gain = params[GAIN_PARAM].getValue();
        for (int i = 0; i < BINS; i++) {
            float mag = std::sqrt(re[i] * re[i] + im[i] * im[i]) / (FFT_SIZE * 0.25f);
            float db = 20.f * std::log10(mag * gain + 1e-9f);
            // Gentle smoothing against the previous frame.
            magDb[back][i] = std::max(db, magDb[front.load()][i] - 6.f);
        }
        front.store(back);
        // Waterfall row: peak dB per log-frequency column, 20 Hz - 20 kHz.
        std::lock_guard<std::mutex> lock(wfMutex);
        for (int c = 0; c < WF_BINS; c++) {
            float f0 = 20.f * std::pow(1000.f, c / (float)WF_BINS);
            float f1 = 20.f * std::pow(1000.f, (c + 1) / (float)WF_BINS);
            int b0 = clamp((int)(f0 / sampleRate * FFT_SIZE), 1, BINS - 1);
            int b1 = clamp((int)(f1 / sampleRate * FFT_SIZE), b0, BINS - 1);
            float peak = -120.f;
            for (int b = b0; b <= b1; b++) peak = std::max(peak, magDb[back][b]);
            waterfall[wfHead][c] = peak;
        }
        wfHead = (wfHead + 1) % WF_ROWS;
    }

    void process(const ProcessArgs& args) override {
        sampleRate = args.sampleRate;
        float in = inputs[AUDIO_INPUT].getVoltage();
        outputs[THRU_OUTPUT].setVoltage(in);
        ring[writePos] = in * 0.2f;  // 5V nominal -> ~1.0
        writePos = (writePos + 1) % FFT_SIZE;
        if (++sinceFft >= 1024) {
            sinceFft = 0;
            if (params[FREEZE_PARAM].getValue() < 0.5f) computeFft();
        }
    }
};

struct SpectralDisplay : Widget {
    SpectralRunner* module = nullptr;
    void draw(const DrawArgs& args) override {
        float w = box.size.x, h = box.size.y;
        nvgBeginPath(args.vg);
        nvgRoundedRect(args.vg, 0, 0, w, h, 6.f);
        nvgFillColor(args.vg, nvgRGB(0x0d, 0x0d, 0x12));
        nvgFill(args.vg);
        nvgStrokeColor(args.vg, nvgRGBA(0xff, 0x8c, 0x1a, 0x99));
        nvgStrokeWidth(args.vg, 1.f);
        nvgStroke(args.vg);
        // Hard-clip everything below to the display window so spectrum /
        // waterfall can never paint outside it (hot low-frequency content
        // + display gain used to push the trace toward the top edge).
        nvgScissor(args.vg, 1.f, 1.f, w - 2.f, h - 2.f);

        int mode = module ? (int)std::round(module->params[SpectralRunner::MODE_PARAM].getValue()) : 0;
        float specH = mode == 1 ? h : (mode == 2 ? 0.f : h * 0.55f);
        float wfY = specH, wfH = h - specH;
        auto freqX = [&](float f) {
            return w * std::log10(f / 20.f) / 3.f;  // 20 Hz .. 20 kHz
        };
        // Grid
        nvgStrokeColor(args.vg, nvgRGBA(0xff, 0xba, 0x08, 0x2e));
        nvgStrokeWidth(args.vg, 0.7f);
        const float gridF[5] = {100.f, 500.f, 1000.f, 5000.f, 10000.f};
        for (int i = 0; i < 5; i++) {
            nvgBeginPath(args.vg);
            nvgMoveTo(args.vg, freqX(gridF[i]), 2.f);
            nvgLineTo(args.vg, freqX(gridF[i]), h - 2.f);
            nvgStroke(args.vg);
        }
        std::shared_ptr<Font> font = APP->window->loadFont(
            asset::system("res/fonts/DejaVuSans.ttf"));
        if (font) {
            nvgFontFaceId(args.vg, font->handle);
            nvgFontSize(args.vg, 8.f);
            nvgFillColor(args.vg, nvgRGBA(0xff, 0xf3, 0xe0, 0xb0));
            nvgTextAlign(args.vg, NVG_ALIGN_CENTER | NVG_ALIGN_TOP);
            nvgText(args.vg, freqX(100.f), 3.f, "100", nullptr);
            nvgText(args.vg, freqX(1000.f), 3.f, "1k", nullptr);
            nvgText(args.vg, freqX(10000.f), 3.f, "10k", nullptr);
        }
        if (!module) { nvgResetScissor(args.vg); return; }

        if (specH > 0.f) {
            const float* mag = module->magDb[module->front.load()];
            float sr = module->sampleRate;
            nvgBeginPath(args.vg);
            nvgMoveTo(args.vg, 0.f, specH);
            int cols = std::max(16, (int)w);
            for (int px = 0; px <= cols; px++) {
                float f = 20.f * std::pow(1000.f, px / (float)cols);
                int b = clamp((int)(f / sr * SpectralRunner::FFT_SIZE),
                              1, SpectralRunner::BINS - 1);
                float db = clamp(mag[b], -90.f, 0.f);
                // 12px headroom at top; clamp y inside the spectrum area
                // regardless of gain so peaks cap instead of overflowing.
                float y = clamp(specH - (db + 90.f) / 90.f * (specH - 12.f),
                                12.f, specH);
                nvgLineTo(args.vg, px / (float)cols * w, y);
            }
            nvgLineTo(args.vg, w, specH);
            nvgClosePath(args.vg);
            NVGpaint paint = nvgLinearGradient(args.vg, 0, 0, 0, specH,
                nvgRGBA(0xff, 0xba, 0x08, 0xd9), nvgRGBA(0xff, 0x8c, 0x1a, 0x33));
            nvgFillPaint(args.vg, paint);
            nvgFill(args.vg);
            nvgStrokeColor(args.vg, nvgRGB(0xff, 0xba, 0x08));
            nvgStrokeWidth(args.vg, 1.4f);
            nvgStroke(args.vg);
        }
        if (wfH > 0.f) {
            std::lock_guard<std::mutex> lock(module->wfMutex);
            float cellW = w / SpectralRunner::WF_BINS;
            float cellH = wfH / SpectralRunner::WF_ROWS;
            for (int r = 0; r < SpectralRunner::WF_ROWS; r++) {
                int row = (module->wfHead - 1 - r + SpectralRunner::WF_ROWS * 2)
                        % SpectralRunner::WF_ROWS;
                for (int c = 0; c < SpectralRunner::WF_BINS; c++) {
                    float t = clamp((module->waterfall[row][c] + 90.f) / 80.f, 0.f, 1.f);
                    if (t < 0.03f) continue;
                    // charcoal -> ember purple -> orange -> gold
                    int R = (int)(30 + 225 * std::pow(t, 1.4f));
                    int G = (int)(16 + 170 * std::pow(t, 2.6f));
                    int B = (int)(40 * (1.f - t) + 8 * t);
                    nvgBeginPath(args.vg);
                    // +0.6 overlap avoids seams, but never past the window edge.
                    nvgRect(args.vg, c * cellW, wfY + r * cellH,
                            std::min(cellW + 0.6f, w - c * cellW),
                            std::min(cellH + 0.6f, h - (wfY + r * cellH)));
                    nvgFillColor(args.vg, nvgRGB(R, G, B));
                    nvgFill(args.vg);
                }
            }
        }
        nvgResetScissor(args.vg);
    }
};

struct SpectralDragHandle : Widget {
    SpectralRunner* module = nullptr;
    float startHp = 24.f;
    void onDragStart(const DragStartEvent& e) override {
        if (module) startHp = module->params[SpectralRunner::WIDTH_PARAM].getValue();
        Widget::onDragStart(e);
    }
    void onDragMove(const DragMoveEvent& e) override {
        if (!module) return;
        // mouseDelta is in rack px; accumulate via the param itself.
        float hp = module->params[SpectralRunner::WIDTH_PARAM].getValue()
                 + e.mouseDelta.x / RACK_GRID_WIDTH;
        hp = clamp(std::round(hp), 12.f, 40.f);
        module->paramQuantities[SpectralRunner::WIDTH_PARAM]->setValue(hp);
    }
    void draw(const DrawArgs& args) override {
        nvgStrokeColor(args.vg, nvgRGBA(0xff, 0xba, 0x08, 0x80));
        nvgStrokeWidth(args.vg, 1.6f);
        for (int i = -1; i <= 1; i++) {
            nvgBeginPath(args.vg);
            nvgMoveTo(args.vg, box.size.x / 2.f + i * 3.f, box.size.y / 2.f - 14.f);
            nvgLineTo(args.vg, box.size.x / 2.f + i * 3.f, box.size.y / 2.f + 14.f);
            nvgStroke(args.vg);
        }
    }
};

struct SpectralRunnerWidget : ModuleWidget {
    SpectralDisplay* display = nullptr;
    SpectralDragHandle* handle = nullptr;
    Widget* screws[4] = {};
    ParamWidget* widthKnob = nullptr;
    PortWidget* thruPort = nullptr;
    int curHp = 24;

    SpectralRunnerWidget(SpectralRunner* module) {
        setModule(module);
        box.size = Vec(24 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT);
        display = new SpectralDisplay();
        display->module = module;
        display->box.pos = Vec(14.f, 56.f);
        display->box.size = Vec(box.size.x - 28.f, 205.f);
        addChild(display);
        for (int i = 0; i < 4; i++) {
            screws[i] = createWidget<ScrewSilver>(Vec(0, 0));
            addChild(screws[i]);
        }
        addInput(createInputCentered<PJ301MPort>(Vec(38, 318), module, SpectralRunner::AUDIO_INPUT));
        addParam(createParamCentered<RoundBlackKnob>(Vec(92, 318), module, SpectralRunner::GAIN_PARAM));
        addParam(createParamCentered<CKSS>(Vec(140, 318), module, SpectralRunner::FREEZE_PARAM));
        widthKnob = createParamCentered<RoundSmallBlackKnob>(Vec(0, 318), module, SpectralRunner::WIDTH_PARAM);
        addParam(widthKnob);
        thruPort = createOutputCentered<PJ301MPort>(Vec(0, 318), module, SpectralRunner::THRU_OUTPUT);
        addOutput(thruPort);
        handle = new SpectralDragHandle();
        handle->module = module;
        handle->box.size = Vec(12.f, 120.f);
        addChild(handle);
        layout(24);
    }

    void layout(int hp) {
        curHp = hp;
        box.size.x = hp * RACK_GRID_WIDTH;
        display->box.size.x = box.size.x - 28.f;
        screws[0]->box.pos = Vec(RACK_GRID_WIDTH, 0);
        screws[1]->box.pos = Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0);
        screws[2]->box.pos = Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH);
        screws[3]->box.pos = Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH);
        widthKnob->box.pos.x = box.size.x - 92.f - widthKnob->box.size.x / 2.f;
        thruPort->box.pos.x = box.size.x - 38.f - thruPort->box.size.x / 2.f;
        handle->box.pos = Vec(box.size.x - 12.f, 110.f);
    }

    void step() override {
        ModuleWidget::step();
        if (module) {
            int hp = clamp((int)std::round(
                module->params[SpectralRunner::WIDTH_PARAM].getValue()), 12, 40);
            if (hp != curHp) layout(hp);
        }
    }

    void draw(const DrawArgs& args) override {
        float w = box.size.x;
        // Scene-matched panel (see tools/make_panels.py): dusk gradient,
        // low sun glow, fence line along the bottom at the shared Y.
        NVGpaint bg = nvgLinearGradient(args.vg, 0, 0, 0, RACK_GRID_HEIGHT,
            nvgRGB(0x2b, 0x2b, 0x30), nvgRGB(0x10, 0x10, 0x13));
        nvgBeginPath(args.vg);
        nvgRect(args.vg, 0, 0, w, RACK_GRID_HEIGHT);
        nvgFillPaint(args.vg, bg);
        nvgFill(args.vg);
        NVGpaint sun = nvgRadialGradient(args.vg, w * 0.72f, 352.f, 10.f, 150.f,
            nvgRGBA(0xff, 0x8c, 0x1a, 0x59), nvgRGBA(0xff, 0x8c, 0x1a, 0x00));
        nvgBeginPath(args.vg);
        nvgRect(args.vg, 0, 180.f, w, 200.f);
        nvgFillPaint(args.vg, sun);
        nvgFill(args.vg);
        // Fence rails + posts at the scene-shared heights.
        nvgFillColor(args.vg, nvgRGB(0x17, 0x12, 0x0e));
        nvgBeginPath(args.vg);
        nvgRect(args.vg, 0, 352.f, w, 28.f);
        nvgFill(args.vg);
        nvgStrokeColor(args.vg, nvgRGBA(0xff, 0xba, 0x08, 0xb3));
        nvgStrokeWidth(args.vg, 2.f);
        for (float y : {356.f, 366.f}) {
            nvgBeginPath(args.vg);
            nvgMoveTo(args.vg, 0, y);
            nvgLineTo(args.vg, w, y);
            nvgStroke(args.vg);
        }
        nvgFillColor(args.vg, nvgRGBA(0xff, 0xba, 0x08, 0xb3));
        for (float x = 30.f; x < w; x += 60.f) {
            nvgBeginPath(args.vg);
            nvgRect(args.vg, x, 348.f, 5.f, 30.f);
            nvgFill(args.vg);
        }
        std::shared_ptr<Font> font = APP->window->loadFont(
            asset::system("res/fonts/DejaVuSans-Bold.ttf"));
        if (font) {
            nvgFontFaceId(args.vg, font->handle);
            nvgTextAlign(args.vg, NVG_ALIGN_CENTER | NVG_ALIGN_BASELINE);
            nvgFillColor(args.vg, nvgRGB(0xff, 0xba, 0x08));
            nvgFontSize(args.vg, 15.f);
            nvgText(args.vg, w / 2.f, 26.f, "SPECTRALRUNNER", nullptr);
            nvgFontSize(args.vg, 8.f);
            nvgFillColor(args.vg, nvgRGB(0xff, 0xf3, 0xe0));
            nvgText(args.vg, w / 2.f, 42.f, "FFT SPECTRUM + WATERFALL  -  DRAG RIGHT EDGE TO RESIZE", nullptr);
            nvgFontSize(args.vg, 9.f);
            nvgFillColor(args.vg, nvgRGB(0xff, 0xba, 0x08));
            nvgText(args.vg, 38.f, 292.f, "IN", nullptr);
            nvgText(args.vg, 92.f, 292.f, "GAIN", nullptr);
            nvgText(args.vg, 140.f, 292.f, "FREEZE", nullptr);
            nvgText(args.vg, w - 92.f, 292.f, "WIDTH", nullptr);
            nvgText(args.vg, w - 38.f, 292.f, "THRU", nullptr);
            nvgFontSize(args.vg, 10.f);
            nvgText(args.vg, w / 2.f, 374.f, "SquirrelSynths", nullptr);
        }
        ModuleWidget::draw(args);
    }

    void appendContextMenu(ui::Menu* menu) override {
        SpectralRunner* m = dynamic_cast<SpectralRunner*>(module);
        if (!m) return;
        menu->addChild(new ui::MenuSeparator);
        menu->addChild(createIndexSubmenuItem("Display mode",
            {"Spectrum + waterfall", "Spectrum", "Waterfall"},
            [=]() { return (size_t)std::round(m->params[SpectralRunner::MODE_PARAM].getValue()); },
            [=](size_t i) { m->paramQuantities[SpectralRunner::MODE_PARAM]->setValue((float)i); }));
        menu->addChild(createIndexSubmenuItem("Panel width",
            {"12 HP", "16 HP", "20 HP", "24 HP", "28 HP", "32 HP", "36 HP", "40 HP"},
            [=]() { return (size_t)clamp(((int)std::round(
                m->params[SpectralRunner::WIDTH_PARAM].getValue()) - 12) / 4, 0, 7); },
            [=](size_t i) { m->paramQuantities[SpectralRunner::WIDTH_PARAM]
                                ->setValue(12.f + 4.f * (float)i); }));
    }
};

Model* modelSpectralRunner = createModel<SpectralRunner, SpectralRunnerWidget>("SpectralRunner");
