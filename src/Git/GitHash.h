// TortoiseGit - a Windows shell extension for easy version control

// Copyright (C) 2008-2023, 2025-2026 - TortoiseGit

// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software Foundation,
// 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
//

#pragma once
#define GIT_HASH_SHA1_SIZE 20
#define GIT_HASH_SHA256_SIZE 32
#define GIT_HASH_MAX_SIZE GIT_HASH_SHA256_SIZE

/* also see gitdll.c */
static_assert(sizeof(git_oid::id) == GIT_HASH_MAX_SIZE, "hash size needs to be the same as in libgit2");

#define GIT_REV_SHA1_ZERO_C "0000000000000000000000000000000000000000"
#define GIT_REV_SHA1_ZERO _T(GIT_REV_SHA1_ZERO_C)
#define GIT_REV_SHA256_ZERO_C "0000000000000000000000000000000000000000000000000000000000000000"
#define GIT_REV_SHA256_ZERO _T(GIT_REV_SHA256_ZERO_C)
static_assert(sizeof(GIT_REV_SHA1_ZERO_C) == 2 * GIT_HASH_SHA1_SIZE + 1);
static_assert(sizeof(GIT_REV_SHA256_ZERO_C) == 2 * GIT_HASH_SHA256_SIZE + 1);

/** The type of object id. */
enum class GIT_HASH_TYPE : unsigned char
{
	GIT_HASH_UNKNOWN = 0, /**< UNKNOWN, not initialized yet */
	GIT_HASH_SHA1 = 1, /**< SHA1 */
	GIT_HASH_SHA256 = 2 /**< SHA256 */
};
#define GIT_HASH_DEFAULT GIT_HASH_SHA1
static_assert(GIT_OID_SHA1 == static_cast<int>(GIT_HASH_TYPE::GIT_HASH_SHA1), "needs to be the same in libgit2");
static_assert(GIT_OID_SHA256 == static_cast<int>(GIT_HASH_TYPE::GIT_HASH_SHA256), "needs to be the same in libgit2");

class CGitHash;
template<>
struct std::hash<CGitHash>;

class CGitHash
{
private:
	/** type of object id */
	GIT_HASH_TYPE m_type = GIT_HASH_TYPE::GIT_HASH_DEFAULT;

	/** raw binary formatted id */
	unsigned char m_hash[GIT_HASH_MAX_SIZE]{};

public:
	CGitHash() = default;
	CGitHash(GIT_HASH_TYPE type)
		: m_type(type)
	{
		ASSERT(type != GIT_HASH_TYPE::GIT_HASH_UNKNOWN);
	}
	CGitHash(const git_oid* oid)
	{
		ASSERT(oid);
		static_assert(sizeof(CGitHash) == sizeof(git_oid), "must be equal");
		static_assert(&(((CGitHash*)nullptr)->m_hash) == &(((git_oid*)nullptr)->id), "must be equal");
		static_assert(&(((CGitHash*)nullptr)->m_type) == (void*)&(((git_oid*)nullptr)->type), "must be equal");
		git_oid_cpy(reinterpret_cast<git_oid*>(this), oid);
		ASSERT(m_type != GIT_HASH_TYPE::GIT_HASH_UNKNOWN);
	}
	CGitHash(const git_oid& oid)
		: CGitHash(&oid)
	{
	}
	CGitHash& operator = (const git_oid* oid)
	{
		git_oid_cpy(reinterpret_cast<git_oid*>(this), oid);
		ASSERT(m_type != GIT_HASH_TYPE::GIT_HASH_UNKNOWN);
		return *this;
	}
	CGitHash& operator = (const git_oid& oid)
	{
		*this = &oid;
		return *this;
	}

	inline constexpr static size_t HashLength(GIT_HASH_TYPE type)
	{
		if (type == GIT_HASH_TYPE::GIT_HASH_SHA1)
			return GIT_HASH_SHA1_SIZE;
		else if (type == GIT_HASH_TYPE::GIT_HASH_SHA256)
			return GIT_HASH_SHA256_SIZE;

		ASSERT(false);
		return GIT_HASH_MAX_SIZE;
	}

private:
	inline size_t HashLength() const
	{
		return HashLength(m_type);
	}

public:
#ifdef TGIT_TESTS_ONLY
	static CGitHash FromHexStr(const wchar_t* str, GIT_HASH_TYPE type, bool* isHash = nullptr)
	{
		return FromHexStr(std::wstring_view(str), type, isHash);
	}
#endif
	template <typename T>
	static CGitHash FromHexStr(const T& str, GIT_HASH_TYPE type, bool* isHash = nullptr)
	{
		static_assert(std::is_assignable_v<T, const CString&> || std::is_assignable_v<T, const CStringA&> || std::is_assignable_v<T, const std::string_view&> || std::is_assignable_v<T, const std::wstring_view&>, "only applicable to 'const CString&', 'const CStringA&', 'std::string_view&' and 'std::string_view&'");
		const size_t hashLength = HashLength(type);
		if constexpr (!(std::is_assignable_v<T, const std::string_view&> || std::is_assignable_v<T, const std::wstring_view&>))
		{
			if (str.GetLength() != 2 * static_cast<int>(hashLength))
			{
				if (isHash)
					*isHash = false;
				return CGitHash{ type };
			}
		}
		else
		{
			if (str.size() != 2 * static_cast<size_t>(hashLength))
			{
				if (isHash)
					*isHash = false;
				return CGitHash{ type };
			}
		}

		CGitHash hash{ type };
		for (int i = 0; i < static_cast<int>(hashLength); ++i)
		{
			unsigned char a = 0;
			for (int j = 2 * i; j <= 2 * i + 1; ++j)
			{
				a = a << 4;

				const auto ch = str[j];
				static_assert('_' == L'_', "This method expects that char and wchar_t literals are comparable for ASCII characters");
				if (ch >= '0' && ch <= '9')
					a |= (ch - '0') & 0xF;
				else if (ch >= 'A' && ch <= 'F')
					a |= ((ch - 'A') & 0xF) + 10;
				else if (ch >= 'a' && ch <= 'f')
					a |= ((ch - 'a') & 0xF) + 10;
				else
				{
					if (isHash)
						*isHash = false;
					return CGitHash{ type };
				}
			}
			hash.m_hash[i] = a;
		}
		if (isHash)
			*isHash = true;
		return hash;
	}

	template<size_t Length>
	static CGitHash FromRaw(const unsigned char(&raw)[Length], unsigned int type)
	{
		static_assert(Length >= GIT_HASH_SHA1_SIZE);
		static_assert(Length <= GIT_HASH_MAX_SIZE);
		CGitHash hash{ static_cast<GIT_HASH_TYPE>(type) };
		memcpy(hash.m_hash, raw, HashLength(static_cast<GIT_HASH_TYPE>(type)));
		return hash;
	}

	void Empty()
	{
		memset(m_hash, 0, GIT_HASH_MAX_SIZE);
	}
	inline bool IsEmpty() const
	{
		const size_t hashLength = HashLength(m_type);
		static const unsigned char empty[GIT_HASH_MAX_SIZE]{};
		return memcmp(m_hash, empty, hashLength) == 0;
	}

	CString ToString() const
	{
		return ToString(2 * static_cast<int>(HashLength(m_type)));
	}

	CString ToString(const int len) const
	{
		ASSERT(m_type != GIT_HASH_TYPE::GIT_HASH_UNKNOWN);
		const size_t hashLength = HashLength(m_type);

		ASSERT(len >= 0 && static_cast<size_t>(len) <= hashLength * 2);
		if (len > static_cast<int>(hashLength) * 2) // just a safeguard, should never happen
			return ToString();

		static constexpr std::wstring_view hex = L"0123456789abcdef";

		CString str;
		wchar_t* p = str.GetBufferSetLength(len);
		for (int i = 0; i < len; ++i)
		{
			const auto byte = m_hash[i / 2];
			p[i] = hex[(i & 1) ? (byte & 0x0F) : (byte >> 4)];
		}
		str.ReleaseBufferSetLength(len);

		return str;
	}

	operator bool() = delete;

	operator const git_oid*() const
	{
		static_assert(sizeof(CGitHash) == sizeof(git_oid), "must be equal");
		static_assert(&(((CGitHash*)nullptr)->m_hash) == &(((git_oid*)nullptr)->id), "must be equal");
		static_assert(&(((CGitHash*)nullptr)->m_type) == (void*)&(((git_oid*)nullptr)->type), "must be equal");
		return reinterpret_cast<const git_oid*>(this);
	}

	const unsigned char* ToRaw() const
	{
		return m_hash;
	}

	int HashType() const
	{
		return static_cast<int>(m_type);
	}

	bool operator == (const CGitHash &hash) const
	{
		ASSERT(m_type != GIT_HASH_TYPE::GIT_HASH_UNKNOWN);
		ASSERT(hash.m_type == m_type);
		return memcmp(m_hash, hash.m_hash, HashLength()) == 0 && hash.m_type == m_type; // TODO, use GIT_HASH_MAX_SIZE?
	}

	bool operator<(const CGitHash& other) const
	{
		ASSERT(m_type == other.m_type);
		return memcmp(m_hash, other.m_hash, HashLength(m_type)) < 0; // TODO, use GIT_HASH_MAX_SIZE?
	}

	bool operator>(const CGitHash& other) const
	{
		ASSERT(m_type == other.m_type);
		return memcmp(m_hash, other.m_hash, HashLength(m_type)) > 0; // TODO, use GIT_HASH_MAX_SIZE?
	}

	bool operator!=(const CGitHash& other) const
	{
		ASSERT(m_type != GIT_HASH_TYPE::GIT_HASH_UNKNOWN);
		ASSERT(m_type == other.m_type);
		return m_type != other.m_type || memcmp(m_hash, other.m_hash, HashLength(m_type)) != 0; // TODO, use GIT_HASH_MAX_SIZE?
	}

	bool MatchesPrefix(const CGitHash& hash, const size_t prefixLen) const
	{
		ASSERT(m_type == hash.m_type);
		const size_t hashLength = HashLength(m_type);
		ASSERT(prefixLen <= 2 * hashLength);
		if (prefixLen > 2 * hashLength) // just a safeguard, should never happen
			return false;

		const size_t fullBytes = prefixLen / 2;

		if (memcmp(m_hash, hash.m_hash, fullBytes) != 0)
			return false;

		return ((prefixLen & 1) == 0) || (m_hash[fullBytes] & 0xF0) == (hash.m_hash[fullBytes] & 0xF0);
	}

	friend struct std::hash<CGitHash>;
};

namespace std
{
	template <>
	struct hash<CGitHash>
	{
		/*
		 * Converts a cryptographic hash (such as SHA-1) into a hash value. Since cryptographic
		 * hashes are designed to be uniformly distributed, this function simply copies the first bytes.
		 * The resulting value depends on platform endianness, so it should not be stored
		 * or transmitted across systems.
		 */
		std::size_t operator()(const CGitHash& k) const
		{
			static_assert(sizeof(size_t) <= sizeof(k.m_hash));
			size_t hash;
			// this makes sure that all reads to the size_t value are aligned
			memcpy(&hash, k.m_hash, sizeof(hash));
			return hash;
		}
	};
}
