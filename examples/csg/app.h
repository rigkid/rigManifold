#pragma once
#include "core/U_core.h"
#include "core/util/CommandLineArgs.h"

class ManifoldApp : public rigkit::IApp {
  public:
	ManifoldApp() {
		window().width = 800;
		window().height = 600;
		window().title = "rigManifold - manifold";
	}
	void parseCommandLineArgs(const rigkit::CommandLineArgs& args) override;
	void setup() override;
	void update(float) override {}
	void draw() override {}
	bool smokeFailed() const { return m_smoke && !m_smokeOk; }

  private:
	bool m_smoke = false;
	bool m_smokeOk = false;
};
