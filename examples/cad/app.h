#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include "core/U_core.h"
#include "core/util/CommandLineArgs.h"
#include "core/util/UndoStack.h"
#include "packs/rigComponent/src/COrthoView.h"
#include "packs/rigSystems/src/OrbitNav.h"

enum class CadSelectMode { Object = 0, Vertex = 1, Face = 2 };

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
	void handleViewportPick();
	void syncPropertiesFromSelection();
	void selectInUi(entt::entity e);
	void openView(rigkit::ecs::COrthoView::Face face);
	void deleteSelection();
	bool canDelete();
	void closeOpenEdits();
	void closeGizmoEdit();
	void syncAfterHistory();
	void pushEdit(std::string label, std::function<void()> undoFn, std::function<void()> redoFn);
	void addCube();
	void addCylinder();
	void addSphere();
	void finishNewSolid(entt::entity e);
	void hookScroll();
	void setSelectMode(CadSelectMode mode);
	bool centralBedRect(float& outX, float& outY, float& outW, float& outH) const;
	bool bedMouse(float& outLocalX, float& outLocalY, float& outW, float& outH) const;
	bool gizmoBlocksNav() const;

	friend struct CadHistory;

	bool m_smoke = false;
	bool m_smokeOk = false;
	bool m_showMode = false;
	uint64_t m_bakeKey = 0;
	rig::OrbitNavState m_orbitNav;
	CadSelectMode m_selectMode = CadSelectMode::Object;
	bool m_pickWasDown = false;
	bool m_pickOnGizmo = false;
	bool m_frameWasDown = false;
	bool m_modeKeyWasDown = false;
	bool m_overGizmo = false;
	bool m_gizmoRectValid = false;
	float m_gizmoX = 0.f;
	float m_gizmoY = 0.f;
	float m_gizmoW = 0.f;
	float m_gizmoH = 0.f;
	bool m_gizmoUndoOpen = false;
	rigkit::UndoStack m_undo;
	bool m_propUndoOpen = false;
};
