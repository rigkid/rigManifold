#pragma once

#include <cstdint>
#include "core/U_core.h"
#include "core/util/CommandLineArgs.h"

class CadApp : public rigkit::IApp {
  public:
	CadApp() {
		window().width = 1100;
		window().height = 700;
		window().title = "cad";
		settings().appName = "cad";
	}

	void parseCommandLineArgs(const rigkit::CommandLineArgs& args) override;
	void setup() override;
	void update(float dt) override;
	void draw() override {}

	bool smokeFailed() const { return m_smoke && !m_smokeOk; }

  private:
	void setupAuthorUi();
	void maybeRebake();
	void handleViewportNav();
	void syncPropertiesFromSelection();

	bool m_smoke = false;
	bool m_smokeOk = false;
	bool m_showMode = false;
	uint64_t m_bakeKey = 0;
	bool m_navDragging = false;
	double m_navLastX = 0.0;
	double m_navLastY = 0.0;
};
