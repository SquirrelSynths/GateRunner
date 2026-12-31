#ifndef _USE_MATH_DEFINES
#define _USE_MATH_DEFINES
#endif
#pragma once
#include <rack.hpp>
using namespace rack;
extern Plugin* pluginInstance;
extern Model* modelGateRunner;
extern Model* modelLoopRunner;
extern Model* modelStutterRunner;
extern Model* modelSampleRunner;
extern Model* modelEQRunner;
extern Model* modelToneRunner;
extern Model* modelClockRunner;
extern Model* modelChanceRunner;
extern Model* modelQuantRunner;
extern Model* modelTalkRunner;
extern Model* modelMixRunner;
extern Model* modelSpectralRunner;
inline void addScrews(ModuleWidget* w) {
    w->addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
    w->addChild(createWidget<ScrewSilver>(Vec(w->box.size.x - 2 * RACK_GRID_WIDTH, 0)));
    w->addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
    w->addChild(createWidget<ScrewSilver>(Vec(w->box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
}
extern Model* modelChaosRunner;
extern Model* modelAcornRunner;
extern Model* modelFenceRunner;
extern Model* modelPurrRunner;
extern Model* modelBurrowRunner;
