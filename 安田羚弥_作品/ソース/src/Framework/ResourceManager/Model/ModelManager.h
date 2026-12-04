#pragma once
// =====================
// Includes
// =====================

// =====================
// Forward Declarations
// =====================
class Model;
struct ResModel;

// =====================
// ModelManager Class
// =====================
class ModelManager
{
public:

	ModelManager()  = default;
	~ModelManager() = default;

	const std::shared_ptr<Model> LoadModel(const std::string& filename);

	std::future<std::unique_ptr<ResModel>> LoadModelDataAsync(const std::string& filename);

	std::shared_ptr<Model> CreateModelFromData(const std::string& filename, ResModel&& resModel);

	void Term();

	size_t GetModelCount()
	{
		return m_models.size();
	}

private:

	std::unordered_map<std::string, std::shared_ptr<Model>> m_models;
};