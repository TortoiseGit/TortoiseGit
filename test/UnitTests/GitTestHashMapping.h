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

#pragma once

#include <map>
#include <string_view>
#include <gtest/gtest.h>

// Synthetic hashes do not refer to fixture objects and need no mapping.
inline CGitHash TestSyntheticGitHash(CString sha1, GIT_HASH_TYPE hashType)
{
	if (hashType == GIT_HASH_TYPE::GIT_HASH_SHA256)
		sha1 += L"deadbeefdeadbeefdeadbeef";
	return CGitHash::FromHexStr(sha1, hashType);
}

// Include after the headers declaring GIT_HASH_TYPE and CGitHash.
inline const wchar_t* TestHash(const wchar_t* sha1, GIT_HASH_TYPE hashType)
{
	if (hashType == GIT_HASH_TYPE::GIT_HASH_SHA1)
		return sha1;

/*
 * git -C git-repo1 rev-list --all --reflog | git -C git-repo1 fast-export --all --signed-tags=verbatim --stdin --export-marks=/tmp/sha1.marks > /tmp/repo.export
 * git init --bare --object-format=sha256 repo-sha256
 * git -C repo-sha256 fast-import --export-marks=/tmp/sha256.marks < /tmp/repo.export
 * join <(sort -k1,1 /tmp/sha1.marks) <(sort -k1,1 /tmp/sha256.marks) | cut -d' ' -f2,3 > mapping.txt
 * cp -arv git-repo1/logs/ repo-sha256/
 * awk '{ print "s/^" $1 " /" $2 " /"; print "s/ " $1 " / " $2 " /" }' mapping.txt > mapping.sed
 * echo "s/^0\{40\} /0000000000000000000000000000000000000000000000000000000000000000 /" >> mapping.sed
 * echo "s/ 0\{40\} / 0000000000000000000000000000000000000000000000000000000000000000 /" >> mapping.sed
 * find repo-sha256/logs -type f -exec sed -i -f mapping.sed {} +
 * git -C repo-sha256 repack -a -d
 * git -C repo-sha256 config core.bare false
 * awk '{printf "{ L\"%s\", L\"%s\" },\n", $1, $2}' mapping.txt > mapping.inc
 * echo -ne "object 80dfebd4b1ceb28fecfb9c2e8c2860b50fae0bde94c1c5fc3d605aea9b5d763c\ntype commit\ntag all-files-signed\ntagger Sven Strickroth <email@cs-ware.de> 1794900909 +0100\n\nSigned tag\n-----BEGIN PGP SIGNATURE-----\n\niQJPBAABCgA5FiEEKbzCOxwVNVwdJturFlrMtf1RWDkFAmr8A7AbFIAAAAAABAAO\nbWFudTIsMi41KzEuMTIsMiwxAAoJEBZazLX9UVg5lZEP/j0U+N87HNWhRUxuU8D+\nVNiA6MM6UDogz2bCM23Bnlji2GiWjhXQ+Rft4JQsdgkSxO55UsU1qEKG2dH0N8WZ\nnzYmhr9iMXF3ydwo7BaKVa+mSpJMvOz5Gl+ChHNsTy0pi89QdU7eaKhwkh6Srt/U\nbA1wd/w8y1NmRiw4EYOSMEjnLa9sP6VJbQSQOV6hIz903xmlp7s5hALAbB9+iPDE\nGRFT33ocrS6qbk7cdY1S+PtS51a//KudgA4nKvozBkd2pp9VqvHO2QAge5J+1U1C\n43Ow9tFDMg9q0RjJTjDE223pjaryoDzruUpMeZEGLmwo9Wnh2eWRWZ+eK5TjU69l\nrTgQPNK6KHpEH3hy1J0dBVix0z0RFKTvcSMeJ+cGxXZ17AyF/BFZpOKjLkFJtPz1\nWsrsqswy/i8gSU8nvQj/nkwXONd5E/+fQ6A6cMeX9e3s86FyCb6KJJ2Q9Kl+QayY\nZTCbCkb4qY2Ch2zdG/J/E8kB/zQseU/QoePFlWfp/t7cPTnySfj9Jwh/OKBNpeVj\nx/afgnPFvWAxGoyRwxpCK3c+a+FVkashQ/opFgzb5Mo22yKRztw+HedSXM2laAYK\n5kGvTg8HyqXKoCFPP3IPjoeTG3M8esO5C1Gb/YJxNd95XK5GXgAq9hAKrJdYzAjT\nbdIAkqBzDwDEM17d5bBRFAjX\n=TNEE\n-----END PGP SIGNATURE-----\n" | git -C git-repo1.sha256 hash-object -t tag -w --stdin
 * echo -ne "object dc4ea19664ed9d83d321fb072a6a168a93c167bb9a8a7e8808bbffe7767236f9\ntype commit\ntag also-signed\ntagger Sven Strickroth <email@cs-ware.de> 1794900926 +0100\n\nAlso signed\n-----BEGIN PGP SIGNATURE-----\n\niQJPBAABCgA5FiEEKbzCOxwVNVwdJturFlrMtf1RWDkFAmr8A8AbFIAAAAAABAAO\nbWFudTIsMi41KzEuMTIsMiwxAAoJEBZazLX9UVg50kAQAIUiMyZPmTGDRfwEpLdD\nuPr0eOXYmInOjHr++DhsEn5HC9HKUUp6dA0TMtQs5EzAYA6QjknvX3BLPPtNURnf\ne0t78/5NzrFD+5futO+/XmQihs28aTTZ0HaESuXmO3a+AGafXK4nRnkrisFY/C8E\nkV5ydsEp32YwyiI5Jp88VfqEYOlcqbMAcHmNxhi1Lroio5MRuCDO0zv8J+i8D5PM\nItUSxVkHvcaVMl1YeePRQUHK6Kb4gF3WWHWW8stYMSb2P7Zas+i28VcqL3sTlQs7\nkttiT4w5C75/uRoy5OA0hX0m7AJfY4MWF715AG16x4wmAza7e2DL1FczZKSOCPnY\nPNwRByv5OwAnmfytMwNv6ACteuRwlEldNZF0qsl8xXR1lsNlhvRyAfYKwAwjuWHF\n2Tk0YTtsvZim6OtLAM1nZJwqLB+PovlvdtnJql91HHT/9SXxCk6UORvS3OeE8cKq\nBlTqzV3eqp6xPIV6Tb/p1mFru3ZUqQADoMN3YFF/+JoXq7E/awMQE87FrsG4VeSO\ncpewyayKzITjirvyRwriSQAkymgGq0GydZ8+QHTf0Tqw+w8BYKAuw036ZsHG3hCr\n9aZDnhyBZk2ceEYqvydZiQ5cKt+icg8MBG9I+ONiLIjYP3im4hIViPZqwUww0GXf\nXZlGv+ERE3YPWG8GJqxns7gl\n=wHHx\n-----END PGP SIGNATURE-----\n" | git -C git-repo1.sha256 hash-object -t tag -w --stdin
 * echo "f55aae3edb4511323d0e182c40a6f2e4717ca6f7d6c882a2be7ddbf94a052e30" > git-repo1.sha256/refs/tags/all-files-signed
 * echo "e069b5330ebdb3952d948d2f417011340ba86dc113665ccc1ec3b9085b0ffe18" > git-repo1.sha256/refs/tags/also-signed
 * echo -e "[remote \"origin\"]\n	fetch = +refs/heads/*:refs/remotes/origin/*\n	url = https://example.com/git/testing\n[branch \"master\"]\n	remote = origin\n	merge = refs/heads/master" >> git-repo1.sha256/config
 * TODO packed refs
 */

	static const std::map<std::wstring_view, const wchar_t*> mapping
	{
		{ L"313a41bc88a527289c87d7531802ab484715974f", L"80dfebd4b1ceb28fecfb9c2e8c2860b50fae0bde94c1c5fc3d605aea9b5d763c" },
		{ L"a9d53b535cb49640a6099860ac4999f5a0857b91", L"0fb8cc064227cf5e12b8a676ea7b6750fe2077086ed881782aaceb25fa4b033f" },
		{ L"b02add66f48814a73aa2f0876d6bbc8662d6a9a8", L"ba1bfa78595bcb85aaeed7ac21bf376f0eca310a8389c599aa4ca84cb810613e" },
		{ L"844309789a13614b52d5e7cbfe6350dd73d1dc72", L"6bd84a8539b0a59112bd60ddeef599800207d511dfae18df3734b69fabe5e732" },
		{ L"b9ef30183497cdad5c30b88d32dc1bed7951dfeb", L"fbdade390441bc93859700c50eb9d4860f880336cac25b493e691bf8c3e5d959" },
		{ L"10385764a4d42d7428bbeb245015f8f338fc1e40", L"02e5e940b715a8ac5f8f46774d1bb110df5a2a6fcd031b753d6321d9c8f35b78" },
		{ L"c5b89de0335fd674e2e421ac4543098cb2f22cde", L"78f3fd7dc52a1b7a5c5baa91272f9d530a3c53174b482375dbb26247b0c5002f" },
		{ L"560deea87853158b22d0c0fd73f60a458d47838a", L"60a76936943b236aa6a56d70610ef1b38ee005f244e9993b3747e70861fce675" },
		{ L"8eabf9a475b4a15c0f4d2169e5947534dff38037", L"0b6bc1cbe97b9039e975764ce5427e5d9c76c8e121e1bfbee1484e101979af6c" },
		{ L"4517b91ee8f7497d40cf93d112f12196a7cec995", L"db680aa185a1a868285aa9bdd5390e1a54afaca3dae8144a67bfe61524338b3e" },
		{ L"18da7c332dcad0f37f9977d9176dce0b0c66f3eb", L"dc5592b3693d223d44da228719f204300f519046608e6412b15c19965c21cb41" },
		{ L"5e702e1712aa6f8cd8e0328a87be006f3a923710", L"6e089248e5d51ef859df8e5a7e67cae61d03091a5bbc775740bf76ab8b17d753" },
		{ L"35c91b4ae2f77f4f21a7aba56d3c473c705d89e6", L"a293d28ddc86f3ed5badf4dea51257996648e4e60ca138f2f51b9ec9dcf09d79" },
		{ L"49ecdfff36bfe2b9b499b33e5034f427e2fa54dd", L"dc4ea19664ed9d83d321fb072a6a168a93c167bb9a8a7e8808bbffe7767236f9" },
		{ L"ff1fbef1a54a9849afd4a5e94d2ca4d80d5b96c2", L"ed957ee9cdcb467045fd84215a18345029b56248ede5d0f6052beb9a8a0ee4a7" },
		{ L"1fc3c9688e27596d8717b54f2939dc951568f6cb", L"1eff90005d6d2888bcd0cccd56ab9ed870d26b60301cb231c95af020a7b5d9c6" },
		{ L"7c3cbfe13a929d2291a574dca45e4fd2d2ac1aa6", L"b26830050600691b1e0df3b6e5785465cd44dee61343185aa55d28b755e5d730" },
		{ L"32c344625f14ecb16b6f003a77eb7a3d2c15d470", L"f6506431b4810699e31fe80c603e31f960ed114ffe9bc0dfd183d599189678af" },
		{ L"df8019413c88d2aedbf33fc2dac3544312da4c18", L"7c6c4a85aeb8d45e4e7b7bc7a7aefecb1ff771726bd6d9601f4b55fad43f5510" },
		{ L"3686b9cf74f1a4ef96d6bfe736595ef9abf0fb8d", L"a8eea297266230c57fde7ae63f261d3f3055c1c0342f3329dc68977c59ac97ce" },
		{ L"1ce788330fd3a306c8ad37654063ceee13a7f172", L"66168b7529266fc202bbb48c9a7a5ab54db528b9145cd23ea72b8ae13fa4eaf7" },
		{ L"8d1ebbcc7eeb63af10ff8bcf7712afb9fcc90b8a", L"d0b4d12f9b782e9cb65161516e02e434d77b7202f941958a8d4074d4ff74cd17" },
		{ L"aa5b97f89cea6863222823c8289ce392d06d1691", L"31bc0b6359ceb84013d282e418418d013fadec4c67654b15ae28a46563819e38" },
		{ L"2b951c63814dcdde324d13c92cec60d8ae72d1d9", L"063af1927fe5ccf22da26c9c24b3ea075538f55372d7c81158eab87c702ada52" },
		{ L"f28a135f946ddf77cf9280acf926e3296a3c2e34", L"ef5bf549b19f7f36e5f34e29ea3547da9c4f61ef13d4bcc4bbd93f30b78263d5" },
		{ L"6c3179d9a95014ed0e4d19d5dd612de6464f4d36", L"4b598b8593c5f13b35e7abce304551aeab0f6bada30f3c30da1099a55a338f9c" },
		{ L"4c5c93d2a0b368bc4570d5ec02ab03b9c4334d44", L"565522fedeef9e7b51f687898194264024ff9f5ff8cd43959fcec45d42472a20" },
		{ L"31ff87c86e9f6d3853e438cb151043f30f09029a", L"174da21e77dde05b418bd8dfadb1e85d0566ae6365b8a43b985f16ae9de1b3ec" },
		{ L"99d52fb9d453589225475f04521b46d330fff837", L"232354ce3e56a5631218461319c70dbb5c8b0c7f7764451f495d0c68224ed519" },
		// signed references
		{ L"e89cb722e0f9b2eb763bb059dc099ee6c502a6d8", L"99577101a25243f4d7cb3ccb9a67703718c74acbb21d81ea80c9cbd62655d85f" },
		{ L"ab555b2776c6b700ad93848d0dd050e7d08be779", L"ca8743bd36db09fc7e76e64e7e3e94658e60b6210eb27633f9d743c2c6f91d25" },
	};

	const auto it = mapping.find(sha1);
	if (it != mapping.end())
		return it->second;

	ADD_FAILURE() << "Missing SHA-256 mapping for " << ::testing::PrintToString(sha1);
	return L"";
}

inline CStringA TestHashChar(const char* sha1, GIT_HASH_TYPE hashType)
{
	return CUnicodeUtils::GetUTF8(TestHash(CUnicodeUtils::GetUnicode(sha1), hashType));
}

inline CGitHash TestGitHash(const wchar_t* sha1, GIT_HASH_TYPE hashType)
{
	return CGitHash::FromHexStr(TestHash(sha1, hashType), hashType);
}
