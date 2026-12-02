#pragma once

class SceneImGui
{
public:
	
	SceneImGui(BaseScene* pScene)
		: m_pScene(pScene)
	{
	}

	~SceneImGui() 
	{
		m_pScene = nullptr;
	}

	void DrawImGui();

	const GameObject* GetSelctObject() const
	{
		return m_pSelectedObject;
	}

	void SelectClear()
	{
		m_pSelectedObject = nullptr;
	}

private:

	GameObject* DuplicateObject(GameObject* source);
	void DrawGuizmo();

	void PickObject();

	void MoveObjectUP(std::vector<std::unique_ptr<GameObject>>& list, GameObject* object);
	void MoveObjectDown(std::vector<std::unique_ptr<GameObject>>& list, GameObject* object);

	BaseScene* m_pScene = nullptr;

	// 当たり判定の中心オブジェクトのGUID
	Engine::Util::Guid m_collisionCenterGuid;

	GameObject* m_pSelectedObject = nullptr;	// 選択しているオブジェクト
	bool		m_isInspectorLocked = false;	// インスペクター固定フラグ
	char		m_hierarchySearch[256] = "";		// ヒエラルキー検索用文字列
};