/*
 * Copyright (c) 2023-2023 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef META_H
#define META_H

#include "tag.h"

namespace OHOS {
namespace Media {

using MapIt = std::map<Tag, Any>::const_iterator;
class Meta {
public:
    Meta& operator=(const Meta& other)
    {
        map_ = other.map_;
        return *this;
    }

    Meta() {
    };

    Meta(const Meta& other)
    {
        map_ = other.map_;
    }

    ValueType& operator[](const Tag &tag)
    {
        return map_[tag];
    }

    MapIt begin() const // to support for (auto e : Meta), must use begin/end name
    {
        return map_.cbegin();
    }

    MapIt end() const
    {
        return map_.cend();
    }

    void Clear()
    {
        map_.clear();
    }

    MapIt Find(Tag tag) const
    {
        return map_.find(tag);
    }

    bool Empty() const
    {
        return map_.empty();
    }

    template <typename T>
    void SetData(Plugin::Tag id, const T& value)
    {
        map_[id] = value;
    }

    template <typename T>
    bool GetData(Plugin::Tag id, T& value) const
    {
        auto ite = map_.find(id);
        if (ite == map_.end() || !Plugin::Any::IsSameTypeWith<T>(ite->second)) {
            return false;
        }
        value = Plugin::AnyCast<T>(ite->second);
        return true;
    }

    bool GetData(Plugin::Tag id, Plugin::ValueType& value) const
    {
        auto ite = map_.find(id);
        if (ite == map_.end()) {
            return false;
        }
        value = ite->second;
        return true;
    }

    void Remove(Plugin::Tag id)
    {
        auto ite = map_.find(id);
        if (ite != map_.end()) {
            map_.erase(ite);
        }
    }

    void GetKeys(std::vector<Tag>& keys) const
    {
        int cnt = 0;
        keys.resize(map_.size());
        for (const auto& tmp : map_) {
            keys[cnt++] = tmp.first;
        }
    }
private:
    std::map<Tag, Any> map_;
};

} //namespace MEDIA
} //namespace OHOS
#endif // META_H

