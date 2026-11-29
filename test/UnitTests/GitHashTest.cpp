// TortoiseGit - a Windows shell extension for easy version control

// Copyright (C) 2015-2016, 2018-2019, 2025-2026 - TortoiseGit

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

#include "stdafx.h"
#include "GitHash.h"

TEST(CGitHash, Initial)
{
	CGitHash empty;
	EXPECT_TRUE(empty.IsEmpty());
	EXPECT_STREQ(L"0000000000000000000000000000000000000000", GIT_REV_SHA1_ZERO);
	EXPECT_STREQ(GIT_REV_SHA1_ZERO, empty.ToString());
	EXPECT_TRUE(empty == empty);
	EXPECT_FALSE(empty != empty);

	CGitHash hash = CGitHash::FromHexStr(std::string_view("8d1861316061748cfee7e075dc138287978102ab"), GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_FALSE(hash.IsEmpty());
	EXPECT_STREQ(L"8d1861316061748cfee7e075dc138287978102ab", hash.ToString());
	EXPECT_TRUE(hash == hash);
	EXPECT_FALSE(hash != hash);
	EXPECT_FALSE(hash == empty);
	EXPECT_TRUE(hash != empty);

	CGitHash hash2 = CGitHash::FromHexStr(L"8d1861316061748cfee7e075dc138287978102ab", GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_FALSE(hash2.IsEmpty());
	EXPECT_STREQ(L"8d1861316061748cfee7e075dc138287978102ab", hash2.ToString());
	EXPECT_TRUE(hash2 == hash);
	EXPECT_FALSE(hash2 != hash);
	EXPECT_FALSE(hash2 == empty);
	EXPECT_TRUE(hash2 != empty);
	hash2.Empty();
	EXPECT_STREQ(GIT_REV_SHA1_ZERO, hash2.ToString());
	EXPECT_TRUE(hash2 == empty);
	EXPECT_FALSE(hash2 != empty);
	EXPECT_TRUE(hash2.IsEmpty());
	hash2 = CGitHash::FromHexStr(L"8D1861316061748cfEE7e075dc138287978102ab", GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_TRUE(hash2 == hash);
	EXPECT_STREQ(L"8d1861316061748cfee7e075dc138287978102ab", hash2.ToString());

	unsigned char chararray[GIT_HASH_SHA1_SIZE] = { 0x8D, 0x18, 0x61, 0x31, 0x60, 0x61, 0x74, 0x8C, 0xFE, 0xE7, 0xE0, 0x75, 0xDC, 0x13, 0x82, 0x87, 0x97, 0x81, 0x02, 0xAB };
	CGitHash hash3 = CGitHash::FromRaw(chararray, static_cast<unsigned int>(GIT_HASH_TYPE::GIT_HASH_SHA1));
	EXPECT_FALSE(hash3.IsEmpty());
	EXPECT_STREQ(L"8d1861316061748cfee7e075dc138287978102ab", hash3.ToString());
	EXPECT_TRUE(hash3 == hash);
	EXPECT_FALSE(hash3 != hash);
	EXPECT_FALSE(hash3 == empty);
	EXPECT_TRUE(hash3 != empty);

	CGitHash hash4;
	hash4 = CGitHash::FromHexStr(L"8d1861316061748cfee7e075dc138287978102ab", GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_TRUE(hash4 == hash);

	CGitHash hash5;
	hash5 = hash;
	EXPECT_TRUE(hash5 == hash);

	CGitHash hash7 = CGitHash::FromHexStr(L"invalid", GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_TRUE(hash7.IsEmpty());

	CGitHash hash8 = CGitHash::FromHexStr(L"01234567", GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_TRUE(hash8.IsEmpty());

	CGitHash hash9 = CGitHash::FromHexStr(L"Xd1861316061748cfee7e075dc138287978102ab", GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_TRUE(hash9.IsEmpty());
	CGitHash hash10 = CGitHash::FromHexStr(L"ad1861316061748cfee7e075dc138287978102aX", GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_TRUE(hash10.IsEmpty());
	CGitHash hash11 = CGitHash::FromHexStr(L"ad1861316061748cfee7e075dc138287978102abX", GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_TRUE(hash11.IsEmpty());
	CGitHash hash12 = CGitHash::FromHexStr(CStringA("8d1861316061748cfee7e075dc138287978102ab"), GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_TRUE(hash12 == hash);
	CGitHash hash13 = CGitHash::FromHexStr(std::string_view("8d1861316061748cfee7e075dc138287978102abXXX"), GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_FALSE(hash13 == hash);

	bool ok = true;
	CGitHash hash14 = CGitHash::FromHexStr(L"", GIT_HASH_TYPE::GIT_HASH_SHA1, &ok);
	EXPECT_FALSE(ok);
	EXPECT_TRUE(hash14.IsEmpty());

	ok = true;
	CGitHash hash15 = CGitHash::FromHexStr(L"HEAD", GIT_HASH_TYPE::GIT_HASH_SHA1, &ok);
	EXPECT_FALSE(ok);
	EXPECT_TRUE(hash15.IsEmpty());

	ok = false;
	CGitHash hash16 = CGitHash::FromHexStr(L"8d1861316061748cfee7e075dc138287978102ab", GIT_HASH_TYPE::GIT_HASH_SHA1, &ok);
	EXPECT_TRUE(ok);
	EXPECT_FALSE(hash16.IsEmpty());

	ok = false;
	CGitHash hash17 = CGitHash::FromHexStr(L"8d1861316061748cfEE7e075dc138287978102ab", GIT_HASH_TYPE::GIT_HASH_SHA1, &ok);
	EXPECT_TRUE(ok);
	EXPECT_FALSE(hash17.IsEmpty());

	ok = false;
	CGitHash hash18 = CGitHash::FromHexStr(GIT_REV_SHA1_ZERO, GIT_HASH_TYPE::GIT_HASH_SHA1, &ok);
	EXPECT_TRUE(ok);
	EXPECT_TRUE(hash18.IsEmpty());
}

TEST(CGitHash, ToString)
{
	CGitHash hash = CGitHash::FromHexStr(L"0123456789abcdef0123456789abcdef01234567", GIT_HASH_TYPE::GIT_HASH_SHA1);

	EXPECT_STREQ(L"0123456789abcdef0123456789abcdef01234567", hash.ToString());

	EXPECT_STREQ(L"", hash.ToString(0));
	EXPECT_STREQ(L"0", hash.ToString(1));
	EXPECT_STREQ(L"01", hash.ToString(2));
	EXPECT_STREQ(L"01234", hash.ToString(5));
	EXPECT_STREQ(L"0123456", hash.ToString(7));
	EXPECT_STREQ(L"0123456789", hash.ToString(10));
	EXPECT_STREQ(L"0123456789abcdef0123", hash.ToString(20));
	EXPECT_STREQ(L"0123456789abcdef0123456789abcdef01234567", hash.ToString(40));
}

TEST(CGitHash, MatchesPrefix)
{
	CString prefix = L"3012b757c23d16cc915acf60f5e3922d0409187a";
	CGitHash hash = CGitHash::FromHexStr(prefix, GIT_HASH_TYPE::GIT_HASH_SHA1);
	CGitHash prefixHash = CGitHash::FromHexStr(prefix, GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_TRUE(hash.MatchesPrefix(prefixHash, prefix.GetLength()));

	prefix = L"";
	prefixHash = CGitHash::FromHexStr(L"0000000000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_TRUE(hash.MatchesPrefix(prefixHash, prefix.GetLength()));

	prefix = L"3012b757";
	prefixHash = CGitHash::FromHexStr(L"3012b75700000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_TRUE(hash.MatchesPrefix(prefixHash, prefix.GetLength()));

	prefix = L"3012b758";
	prefixHash = CGitHash::FromHexStr(L"3012b75800000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_FALSE(hash.MatchesPrefix(prefixHash, prefix.GetLength()));

	prefix = L"a0";
	prefixHash = CGitHash::FromHexStr(L"a000000000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_FALSE(hash.MatchesPrefix(prefixHash, prefix.GetLength()));

	prefix = L"3012b75";
	prefixHash = CGitHash::FromHexStr(L"3012b75000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_TRUE(hash.MatchesPrefix(prefixHash, prefix.GetLength()));

	prefix = L"3012b76";
	prefixHash = CGitHash::FromHexStr(L"3012b76000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1);
	EXPECT_FALSE(hash.MatchesPrefix(prefixHash, prefix.GetLength()));
}

TEST(CGitHash, stdhash)
{
	// we don't actually care for the exact numbers, these are just checked here to make sure we get what we intended on x86 and x86_64
	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(GIT_REV_SHA1_ZERO, GIT_HASH_TYPE::GIT_HASH_SHA1)), size_t(0));
	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(L"ffffffffffffffff000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1)), SIZE_T_MAX);

	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(L"1000000000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1)), size_t(16));
	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(L"0100000000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1)), size_t(1));
	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(L"1000000000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1)), size_t(16));
	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(L"0100000000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1)), size_t(1));
	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(L"0010000000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1)), size_t(4096));
	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(L"0001000000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1)), size_t(256));
	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(L"0000100000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1)), size_t(1048576));
	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(L"0000000100000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1)), size_t(16777216));
#ifdef WIN64
	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(L"0000000010000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1)), size_t(68719476736));
	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(L"0000000000000010000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1)), size_t(1152921504606846976));
	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(L"0000000000000001000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1)), size_t(72057594037927936));
#else
	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(L"0000000010000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1)), size_t(0));
	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(L"0000000000000010000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1)), size_t(0));
	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(L"0000000000000001000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1)), size_t(0));
#endif
	EXPECT_EQ(std::hash<CGitHash>()(CGitHash::FromHexStr(L"0000000000000000100000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA1)), size_t(0));
}

TEST(CGitHash, Initial_SHA256)
{
	CGitHash empty{ GIT_HASH_TYPE::GIT_HASH_SHA256 };
	EXPECT_TRUE(empty.IsEmpty());
	EXPECT_STREQ(L"0000000000000000000000000000000000000000000000000000000000000000", GIT_REV_SHA256_ZERO);
	EXPECT_STREQ(GIT_REV_SHA256_ZERO, empty.ToString());
	EXPECT_TRUE(empty == empty);
	EXPECT_FALSE(empty != empty);

	CGitHash hash = CGitHash::FromHexStr(std::string_view("0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbee1484e101979af6c"), GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_FALSE(hash.IsEmpty());
	EXPECT_STREQ(L"0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbee1484e101979af6c", hash.ToString());
	EXPECT_TRUE(hash == hash);
	EXPECT_FALSE(hash != hash);
	EXPECT_FALSE(hash == empty);
	EXPECT_TRUE(hash != empty);

	CGitHash hash2 = CGitHash::FromHexStr(L"0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbee1484e101979af6c", GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_FALSE(hash2.IsEmpty());
	EXPECT_STREQ(L"0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbee1484e101979af6c", hash2.ToString());
	EXPECT_TRUE(hash2 == hash);
	EXPECT_FALSE(hash2 != hash);
	EXPECT_FALSE(hash2 == empty);
	EXPECT_TRUE(hash2 != empty);
	hash2.Empty();
	EXPECT_STREQ(GIT_REV_SHA256_ZERO, hash2.ToString());
	EXPECT_TRUE(hash2 == empty);
	EXPECT_FALSE(hash2 != empty);
	EXPECT_TRUE(hash2.IsEmpty());
	hash2 = CGitHash::FromHexStr(L"0b6bc1CBE97b9039E975764ce5427e5d9c76c8e121e1bfbee1484e101979af6c", GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_TRUE(hash2 == hash);
	EXPECT_STREQ(L"0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbee1484e101979af6c", hash2.ToString());

	unsigned char chararray[GIT_HASH_SHA256_SIZE] = { 0x0b, 0x6b, 0xc1, 0xcb, 0xe9, 0x7b, 0x90, 0x39, 0xe9, 0x75, 0x76, 0x4c, 0xe5, 0x42, 0x7e, 0x5d, 0x9c, 0x76, 0xc8, 0xe1, 0x21, 0xe1, 0xbf, 0xbe, 0xe1, 0x48, 0x4e, 0x10, 0x19, 0x79, 0xaf, 0x6c };
	CGitHash hash3 = CGitHash::FromRaw(chararray, static_cast<unsigned int>(GIT_HASH_TYPE::GIT_HASH_SHA256));
	EXPECT_FALSE(hash3.IsEmpty());
	EXPECT_STREQ(L"0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbee1484e101979af6c", hash3.ToString());
	EXPECT_TRUE(hash3 == hash);
	EXPECT_FALSE(hash3 != hash);
	EXPECT_FALSE(hash3 == empty);
	EXPECT_TRUE(hash3 != empty);

	CGitHash hash4;
	hash4 = CGitHash::FromHexStr(L"0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbee1484e101979af6c", GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_TRUE(hash4 == hash);

	CGitHash hash5;
	hash5 = hash;
	EXPECT_TRUE(hash5 == hash);

	CGitHash hash7 = CGitHash::FromHexStr(L"invalid", GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_TRUE(hash7.IsEmpty());

	CGitHash hash8 = CGitHash::FromHexStr(L"01234567", GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_TRUE(hash8.IsEmpty());

	CGitHash hash9 = CGitHash::FromHexStr(L"Xb6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbee1484e101979af6c", GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_TRUE(hash9.IsEmpty());
	CGitHash hash10 = CGitHash::FromHexStr(L"0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbee1484e101979af6X", GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_TRUE(hash10.IsEmpty());
	CGitHash hash11 = CGitHash::FromHexStr(L"0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbee1484e101979af6cX", GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_TRUE(hash11.IsEmpty());
	CGitHash hash12 = CGitHash::FromHexStr(CStringA("0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbee1484e101979af6c"), GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_TRUE(hash12 == hash);
	CGitHash hash13 = CGitHash::FromHexStr(std::string_view("0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbee1484e101979aXXX"), GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_FALSE(hash13 == hash);

	bool ok = true;
	CGitHash hash14 = CGitHash::FromHexStr(L"", GIT_HASH_TYPE::GIT_HASH_SHA256, &ok);
	EXPECT_FALSE(ok);
	EXPECT_TRUE(hash14.IsEmpty());

	ok = true;
	CGitHash hash15 = CGitHash::FromHexStr(L"HEAD", GIT_HASH_TYPE::GIT_HASH_SHA256, &ok);
	EXPECT_FALSE(ok);
	EXPECT_TRUE(hash15.IsEmpty());

	ok = false;
	CGitHash hash16 = CGitHash::FromHexStr(L"0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbee1484e101979af6c", GIT_HASH_TYPE::GIT_HASH_SHA256, &ok);
	EXPECT_TRUE(ok);
	EXPECT_FALSE(hash16.IsEmpty());

	ok = false;
	CGitHash hash17 = CGitHash::FromHexStr(L"0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbee1484e101979af6c", GIT_HASH_TYPE::GIT_HASH_SHA256, &ok);
	EXPECT_TRUE(ok);
	EXPECT_FALSE(hash17.IsEmpty());

	ok = false;
	CGitHash hash18 = CGitHash::FromHexStr(GIT_REV_SHA256_ZERO, GIT_HASH_TYPE::GIT_HASH_SHA256, &ok);
	EXPECT_TRUE(ok);
	EXPECT_TRUE(hash18.IsEmpty());
}

TEST(CGitHash, ToString_SHA256)
{
	CGitHash hash = CGitHash::FromHexStr(L"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef", GIT_HASH_TYPE::GIT_HASH_SHA256);

	EXPECT_STREQ(L"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef", hash.ToString());

	EXPECT_STREQ(L"", hash.ToString(0));
	EXPECT_STREQ(L"0", hash.ToString(1));
	EXPECT_STREQ(L"01", hash.ToString(2));
	EXPECT_STREQ(L"01234", hash.ToString(5));
	EXPECT_STREQ(L"0123456", hash.ToString(7));
	EXPECT_STREQ(L"0123456789", hash.ToString(10));
	EXPECT_STREQ(L"0123456789abcdef0123", hash.ToString(20));
	EXPECT_STREQ(L"0123456789abcdef0123456789abcdef01234567", hash.ToString(40));
	EXPECT_STREQ(L"0123456789abcdef0123456789abcdef012345678", hash.ToString(41));
	EXPECT_STREQ(L"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcde", hash.ToString(63));
	EXPECT_STREQ(L"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef", hash.ToString(64));
}

TEST(CGitHash, MatchesPrefix_SHA256)
{
	CString prefix = L"0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbee1484e101979af6c";
	CGitHash hash = CGitHash::FromHexStr(prefix, GIT_HASH_TYPE::GIT_HASH_SHA256);
	CGitHash prefixHash = CGitHash::FromHexStr(prefix, GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_TRUE(hash.MatchesPrefix(prefixHash, prefix.GetLength()));

	prefix = L"";
	prefixHash = CGitHash::FromHexStr(L"0000000000000000000000000000000000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_TRUE(hash.MatchesPrefix(prefixHash, prefix.GetLength()));

	prefix = L"0b6bc1cb";
	prefixHash = CGitHash::FromHexStr(L"0b6bc1cb00000000000000000000000000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_TRUE(hash.MatchesPrefix(prefixHash, prefix.GetLength()));

	prefix = L"0b6bc1cd";
	prefixHash = CGitHash::FromHexStr(L"0b6bc1cd00000000000000000000000000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_FALSE(hash.MatchesPrefix(prefixHash, prefix.GetLength()));

	prefix = L"0a";
	prefixHash = CGitHash::FromHexStr(L"0a00000000000000000000000000000000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_FALSE(hash.MatchesPrefix(prefixHash, prefix.GetLength()));

	prefix = L"0b6bc1c";
	prefixHash = CGitHash::FromHexStr(L"0b6bc1c000000000000000000000000000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_TRUE(hash.MatchesPrefix(prefixHash, prefix.GetLength()));

	prefix = L"0b6bc1d";
	prefixHash = CGitHash::FromHexStr(L"0b6bc1d000000000000000000000000000000000000000000000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_FALSE(hash.MatchesPrefix(prefixHash, prefix.GetLength()));

	prefix = L"0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbe";
	prefixHash = CGitHash::FromHexStr(L"0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbe0000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_TRUE(hash.MatchesPrefix(prefixHash, prefix.GetLength()));

	prefix = L"0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbf";
	prefixHash = CGitHash::FromHexStr(L"0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbf0000000000000000", GIT_HASH_TYPE::GIT_HASH_SHA256);
	EXPECT_FALSE(hash.MatchesPrefix(prefixHash, prefix.GetLength()));
}
