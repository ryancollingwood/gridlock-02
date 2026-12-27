// ---- no sound at all, for the tests on Linux ----
// They open no window and play nothing, so there they can do without SDL.
void Speaker::start(float, Fill f, void *who) { fill = f, self = who; }
void Speaker::stop() {}
