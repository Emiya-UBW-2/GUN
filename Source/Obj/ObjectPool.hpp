#pragma once

#pragma warning(disable:4464)
#pragma warning(disable:4514)
#pragma warning(disable:4668)
#pragma warning(disable:4710)
#pragma warning(disable:4711)
#pragma warning(disable:5039)

#include <array>
#include <memory>
#include <string>
#include <type_traits>
#include "../Util/Util.hpp"
#include "ObjBase.h"

class ObjectPool : public Util::SingletonBase<ObjectPool> {
private:
	friend class Util::SingletonBase<ObjectPool>;
public:
	static constexpr size_t MaxPoolSize = 64;
private:
	std::array<std::unique_ptr<IModelBase>, MaxPoolSize> m_Pool{};
private:
	ObjectPool(void) noexcept {}
	ObjectPool(const ObjectPool&) = delete;
	ObjectPool(ObjectPool&&) = delete;
	ObjectPool& operator=(const ObjectPool&) = delete;
	ObjectPool& operator=(ObjectPool&&) = delete;
	virtual ~ObjectPool(void) noexcept {
		Clear();
	}
public:
	IModelBase* Acquire(ObjectType type, const std::string& filePath) noexcept {
		for (auto& obj : this->m_Pool) {
			if (!obj) { continue; }
			if (obj->GetIsActive()) { continue; }
			if (obj->GetObjectType() != type) { continue; }
			if (obj->GetFilePath() != filePath) { continue; }

			obj->SetActive(true);
			obj->OnSpawn();
			return obj.get();
		}
		return nullptr; // 空きがない
	}

	// 2. 取得を試み、空きがなければ自動で新規生成・ロードして登録する便利テンプレート関数
	// ※ ModelT は IModelBase を継承し、Load(const char*) を持つクラスを想定
	template<class ModelT>
	ModelT* AcquireOrCreate(ObjectType type, const std::string& filePath) {
		static_assert(std::is_base_of_v<IModelBase, ModelT>, "ModelT must derive from IModelBase");

		// すでにプールに未使用のものがあればそれを返す
		if (auto* existing = Acquire(type, filePath)) {
			return static_cast<ModelT*>(existing);
		}

		// なければ空きスロットを探して新規作成
		for (auto& slot : this->m_Pool) {
			if (slot) { continue; }

			auto newObj = std::make_unique<ModelT>();
			newObj->Load(filePath.c_str());
			newObj->SetActive(true);
			newObj->OnSpawn();

			ModelT* rawPtr = newObj.get();
			slot = std::move(newObj);
			return (ModelT*)slot.get();
		}

		return nullptr; // プールが満杯（MaxPoolSize到達）
	}

	// 外部で生成済みのインスタンスをプールに登録する場合
	IModelBase* Add(std::unique_ptr<IModelBase> model, bool activate = true) noexcept {
		if (!model) { return nullptr; }
		for (auto& slot : this->m_Pool) {
			if (slot) { continue; }
			model->SetActive(activate);
			if (activate) {
				model->OnSpawn();
			}
			slot = std::move(model);
			return slot.get();
		}
		return nullptr;
	}

	void Sub(IModelBase* target) noexcept {
		if (!target || !target->GetIsActive()) { return; }
		target->OnRelease();
		target->SetActive(false);
	}

	void Clear() noexcept {
		for (auto& obj : this->m_Pool) {
			if (obj && obj->GetIsActive()) {
				obj->OnRelease();
			}
			obj.reset();
		}
	}

public:
	void Update(void) noexcept {
		for (auto& obj : this->m_Pool) {
			if (obj && obj->GetIsActive()) {
				obj->Update();
			}
		}
	}

	void Draw(void) const noexcept {
		for (auto& obj : this->m_Pool) {
			if (obj && obj->GetIsActive()) {
				obj->Draw();
			}
		}
	}
	void DrawFront(void) const noexcept {
		for (auto& obj : this->m_Pool) {
			if (obj && obj->GetIsActive()) {
				obj->DrawFront();
			}
		}
	}
	void DrawShadow(void) const noexcept {
		for (auto& obj : this->m_Pool) {
			if (obj && obj->GetIsActive()) {
				obj->DrawShadow();
			}
		}
	}

	// デバッグ用：現在使用中のオブジェクト数を取得
	size_t GetActiveCount() const noexcept {
		size_t count = 0;
		for (const auto& obj : this->m_Pool) {
			if (obj && obj->GetIsActive()) {
				++count;
			}
		}
		return count;
	}
};
