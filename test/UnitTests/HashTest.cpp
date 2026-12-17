// TortoiseGit - a Windows shell extension for easy version control

// Copyright (C) 2026 - TortoiseGit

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
#include "Hash.h"

// The digests contain bytes below 0x10, whose leading zero must be kept
TEST(Hash, GetHashText)
{
	EXPECT_EQ(L"a9993e364706816aba3e25717850c26c9cd0d89d", GetHashText("abc", 3, HashType::HashSha1));
	EXPECT_EQ(L"900150983cd24fb0d6963f7d28e17f72", GetHashText("abc", 3, HashType::HashMd5));
	EXPECT_EQ(L"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", GetHashText("abc", 3, HashType::HashSha256));
}
