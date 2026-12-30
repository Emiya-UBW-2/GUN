#pragma once

#pragma warning(disable:4464)
#pragma warning(disable:4514)
#pragma warning(disable:4668)
#pragma warning(disable:4710)
#pragma warning(disable:4711)
#pragma warning(disable:5039)


#include "../Util/Util.hpp"

#include "Obj.h"

class ObjectPool : public Util::SingletonBase<ObjectPool> {
private:
	friend class Util::SingletonBase<ObjectPool>;
private:
	std::array<std::unique_ptr<IModelBase>, 64>			m_Ammo{};
private:
	ObjectPool(void) noexcept {}
	ObjectPool(const ObjectPool&) = delete;
	ObjectPool(ObjectPool&&) = delete;
	ObjectPool& operator=(const ObjectPool&) = delete;
	ObjectPool& operator=(ObjectPool&&) = delete;
	virtual ~ObjectPool(void) noexcept {
		for (auto& a : this->m_Ammo) {
			a.reset();
		}
	}
public:
	IModelBase* Get(ObjectType type, const std::string& filePath) const noexcept {
		for (auto& a : this->m_Ammo) {
			if (!a) { continue; }
			if (!a->GetIsActive()) { continue; }
			if (a->GetObjectType() != type) { continue; }
			if (a->GetFilePath() != filePath) { continue; }
			return a.get();
		}
	}
	IModelBase* Add(std::unique_ptr<IModelBase>& model) noexcept {
		for (auto& a : this->m_Ammo) {
			if (a) { continue; }
			a = std::move(model);
			return a.get();
		}
		return nullptr;
	}
public:
	void Update(void) noexcept {
	}
};
