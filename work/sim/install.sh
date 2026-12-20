set -euo pipefail
ROOT="$GITHUB_WORKSPACE"
DL="$ROOT/dl"
mkdir -p "$DL" "$ROOT/toolchain/djgpp" "$ROOT/toolchain/dosbox"
cd "$DL"
curl -fsSL --retry 3 --retry-delay 2 -o djdev201.zip 'http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/djgpp/v2/old/djdev201.zip'
curl -fsSL --retry 3 --retry-delay 2 -o bnu27b.zip 'http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/djgpp/v2gnu/bnu27b.zip'
curl -fsSL --retry 3 --retry-delay 2 -o fil316b.zip 'http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/djgpp/v2gnu/fil316b.zip'
curl -fsSL --retry 3 --retry-delay 2 -o mlp107b.zip 'http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/djgpp/v2misc/mlp107b.zip'
curl -fsSL --retry 3 --retry-delay 2 -o csdpmi3b.zip 'http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/djgpp/v2misc/csdpmi3b.zip'
curl -fsSL --retry 3 --retry-delay 2 -o gcc281b.zip 'https://personalpages.surrey.ac.uk/r.bowden/C/dos-gcc/gcc281b.zip'
curl -fsSL --retry 3 --retry-delay 2 -o djgpp201_scitech.exe 'http://egle.lanet.lv/ftp/mirror/x2ftp/msdos/programming/scitech/djgpp.exe'
curl -fsSL --retry 3 --retry-delay 2 -o dosbox-staging.tar.xz 'https://github.com/dosbox-staging/dosbox-staging/releases/download/v0.83.1/dosbox-staging-linux-x86_64-v0.83.1.tar.xz'
sha256sum -c <<'SUMS'
478162f216d84a9e92a2ab7cff6bbb58c4d853ad375d445971333d927176be00  djdev201.zip
8b84740a0021f28791b82c4de809041dd5d808bb376584b1c12404775cb1fd4d  bnu27b.zip
14cecb717519445d24206b86fae5e51fbbf7e7c4cc8ae6d9b8ffedcd3b945d8d  fil316b.zip
3e1794b01954bd39c9e32ff7b4f3c2facf0a53d78729194a27a1e5a0a70d6359  mlp107b.zip
e1dae4feb639ebf3384501de35eaeef1478d1f8f91286dfd803d8422d8452432  csdpmi3b.zip
945434da88c164194bae34aa6bab152ba096eb513c9b3aa964f41f2306b05d76  gcc281b.zip
259592288c10c8c69c8a3255f6a9e3ec8d18d90f631616a7b0535ac14301c214  djgpp201_scitech.exe
3c7c925e28a5c88ae9f9f1a315ad07d91176b135fbe5f6f240eeee148ed176b0  dosbox-staging.tar.xz
SUMS
tar -xJf dosbox-staging.tar.xz -C "$ROOT/toolchain/dosbox" --strip-components=1
cd "$ROOT/toolchain/djgpp"
for z in djdev201 bnu27b fil316b mlp107b csdpmi3b gcc281b; do
  unzip -q -o "$DL/$z.zip"
done
mkdir -p "$ROOT/exwise-src"
cd "$ROOT/exwise-src"
curl -fsSL --retry 3 --retry-delay 2 -o exwise.tar.gz 'https://github.com/lmop/exwise/archive/refs/heads/master.tar.gz'
echo "f12c458d0a1af42c7e4fe0cf0ce1acaa443ba9408568570f48965a0018151051  exwise.tar.gz" | sha256sum -c -
tar -xzf exwise.tar.gz
gcc -O2 -DFUNZIP -DUNIX -o exwise exwise-master/src/exwise.c exwise-master/src/crc32.c exwise-master/src/crypt.c exwise-master/src/globals.c exwise-master/src/inflate.c exwise-master/src/ttyio.c
mkdir -p "$ROOT/toolchain/scitech"
cd "$ROOT/toolchain/scitech"
cp "$DL/djgpp201_scitech.exe" djgpp.exe
"$ROOT/exwise-src/exwise" djgpp.exe > exwise.log 2>&1
cat > "$ROOT/ags_toolchain_manifest.tsv" <<'MANIFEST'
bin/gcc.exe	file613.bin	90227d3528847e69735ef7e916620511
bin/gxx.exe	file353.bin	e8f184808ed8f1d5081d65de3fa66d39
bin/make.exe	file564.bin	15adf87067c937ba9c771b13e2170e4b
lang/cxx/ACG.h	file331.bin	c40c03f2658fce76464d4550f8eae279
lang/cxx/AllocRing.h	file326.bin	e7c562acc1f8527042f17e79cf11259c
lang/cxx/Binomial.h	file325.bin	33c673a5c1349098848a12a8012c09e7
lang/cxx/BitSet.h	file321.bin	dd96688d9358cf30c2569c2e46a5842f
lang/cxx/BitString.h	file320.bin	fd03b6881dff6f62afec44fe91e26aab
lang/cxx/CursesW.h	file296.bin	d3c6db8e6db52e6f2a67126c1a1432bf
lang/cxx/DLList.h	file289.bin	fe41cecd1ae4240fbcb9d811a7810ae6
lang/cxx/DiscUnif.h	file290.bin	e1f34b20f4204b814256d8819ecefd27
lang/cxx/Erlang.h	file287.bin	7432bc7dc3b653a0cc59f524c4be482d
lang/cxx/Fix.h	file286.bin	c2a9f56c583219ac12e3eb3145411dd1
lang/cxx/Fix16.h	file285.bin	00c23a82583e69decc0f2563b376424f
lang/cxx/Fix24.h	file284.bin	773b27486777c2a07186b492fb333813
lang/cxx/Geom.h	file158.bin	5319f5087228f560019ace3e0da8a65d
lang/cxx/GetOpt.h	file157.bin	988960a567902bb9eb5db30227bb83ae
lang/cxx/HypGeom.h	file148.bin	e65c6bf48998bc168bee4408c6d6c0f6
lang/cxx/Incremental.h	file147.bin	2c11fcd3cd7664f1686c42d5596eb97a
lang/cxx/Integer.h	file145.bin	677765d72147844810e37653dc32782f
lang/cxx/LogNorm.h	file129.bin	9bf2af8675921ab03675e04ead86625a
lang/cxx/MLCG.h	file124.bin	b5bc22597cd47def5ea0b294cf5fa7c9
lang/cxx/NegExp.h	file121.bin	cfbf4a86a3c726b04f44d383572304ec
lang/cxx/Normal.h	file120.bin	c916f6bc2045efa3911ca6ecdc4bcb1e
lang/cxx/Obstack.h	file118.bin	bf8290deed135cb8b62fc869534b5d37
lang/cxx/Pix.h	file112.bin	aeff36ea04825d761360c7b2cc91d38c
lang/cxx/PlotFile.h	file111.bin	9858a30903019e53b0e2bea36894f427
lang/cxx/Poisson.h	file110.bin	675e51c5b9f7f83120f53b226b38a1e9
lang/cxx/RNG.h	file102.bin	a284389f5bb4034146932973c6c22dcb
lang/cxx/Random.h	file105.bin	2528fcdab2474d93a87bcf52c3f30cfb
lang/cxx/Rational.h	file104.bin	b7e6e325a1987bdfb386dc3c23e15602
lang/cxx/RndInt.h	file103.bin	803d451a1896bb24bf4b3ef6d93c5459
lang/cxx/SFile.h	file96.bin	f8dc673032545a1d9c6f014b47404c28
lang/cxx/SLList.h	file93.bin	02f360d9c351f6c7525af89897130ab3
lang/cxx/SmplHist.h	file92.bin	a5d1a8397c81bc977eec4ae1230c02b9
lang/cxx/SmplStat.h	file91.bin	5fc6e5f7500d491c70cc4fccd68bc112
lang/cxx/Uniform.h	file32.bin	1a13164210b1073053833a196383aec5
lang/cxx/Weibull.h	file28.bin	a1021f4857178cd4ca56d981c08e8bda
lang/cxx/_Complex.h	file27.bin	b5c1d0381e97251ccc282990cf3764e1
lang/cxx/_G_config.h	file26.bin	7dca9b5b006a1550f0c69a889db822d8
lang/cxx/_Regex.h	file24.bin	b611b86c5e1bb32f78c9c24edcf3d854
lang/cxx/_String.h	file23.bin	85e7e680adf147a299d7a44fef04b6d6
lang/cxx/_iostreamP.h	file25.bin	e16f12a15103c571249d6c3f046ee203
lang/cxx/algo.h	file330.bin	6407e519d5b3285a1b2e9f46e949562d
lang/cxx/algobase.h	file329.bin	3ad3565c83c5b89522a4f9618a2c1453
lang/cxx/algorithm	file328.bin	c980493ba3a1b2766fbf6f6306e66785
lang/cxx/alloc.h	file327.bin	40f5625476d8c7b19b0b5a7bf3f00a51
lang/cxx/bitdo1.h	file324.bin	eab47e8a558525cbcee229bca87cd753
lang/cxx/bitdo2.h	file323.bin	9b41a0b83665599e9a7562bdbe300aff
lang/cxx/bitprims.h	file322.bin	2a049410860327823272d6cd4b84d6a7
lang/cxx/bool.h	file319.bin	4080193098f8bc5b908fbd9b4fdce75f
lang/cxx/builtin.h	file318.bin	84bff78710065d223afc7c6372864605
lang/cxx/builtinbuf.h	file317.bin	7a25432af87a60cb19510591f64194e7
lang/cxx/bvector.h	file316.bin	f6c27fbd0ef6336e7f844336627aa00e
lang/cxx/cassert	file315.bin	79a2cd691aa3711ec35787f9b4daea60
lang/cxx/cctype	file314.bin	099a16199dfa2eed00795236f0a79f1b
lang/cxx/cerrno	file313.bin	3c312ef1de6d593cc57c610de0de937d
lang/cxx/cfloat	file312.bin	7d0020864bc22def5bdcabbdf683b3e2
lang/cxx/ciso646	file311.bin	7888e0736e0950d931e2493ede6f58a9
lang/cxx/climits	file310.bin	1505476443843670c8f6b0273d812206
lang/cxx/clocale	file309.bin	0281f1693f2c9f00ef9cb0348fe70a90
lang/cxx/cmath	file308.bin	76d0b0a02afa379bd4a4f801a1d71bc2
lang/cxx/compare.h	file307.bin	5e60667e14f2b12ac4a0b541e4f5d3a9
lang/cxx/complex	file306.bin	2fe7f201d4e492f974fea7b90861e6a8
lang/cxx/complex.h	file305.bin	c8c322c22d452ef989dc2403a6fb4ee7
lang/cxx/csetjmp	file304.bin	ecc052f39f6313ded8c5a5dda675bb49
lang/cxx/csignal	file303.bin	b7272949c502c0c46716e21e4c4fa83a
lang/cxx/cstdarg	file302.bin	a9e6bc71879de96d87270691af885edf
lang/cxx/cstddef	file301.bin	208e7c6b278e5c2c2b3b634312f1b6c0
lang/cxx/cstdio	file300.bin	e159de36b0764caead301f590af70819
lang/cxx/cstdlib	file299.bin	1208343f2fef255c58f6b439d2306abf
lang/cxx/cstring	file298.bin	4fb6caca581ef7afceeafadd99ca472c
lang/cxx/ctime	file297.bin	30f718b231b807ed2b3714da09da3271
lang/cxx/cwchar	file295.bin	7cdb03f71d63bb550b244ab78584176c
lang/cxx/cwctype	file294.bin	f6b2e1a0f77d2a09897a08992e663c1f
lang/cxx/defalloc.h	file293.bin	19acce0b6a7925d38aa5af0748e81f06
lang/cxx/deque	file292.bin	96fefae9142a16b51f6b38d02300031f
lang/cxx/deque.h	file291.bin	ba7eb4be48e2db4e70ffcfef2f705aef
lang/cxx/editbuf.h	file288.bin	e909d65a5cbd6672fcdccc1f11caadd5
lang/cxx/floatio.h	file283.bin	e2d06cb5157950f686e0c3e775395c3d
lang/cxx/fstream	file282.bin	6ae1df4168bee88d0f6a74df23c02aea
lang/cxx/fstream.h	file281.bin	b89eace62e2eda827b6429765d5f797b
lang/cxx/function.h	file280.bin	9fae007d0e7f1c58a8fc2038449db69a
lang/cxx/functional	file279.bin	724b666833555d94619ce8085230f18c
lang/cxx/gen/AVLMap.ccP	file276.bin	4739bd8effcd595cfd2c21ad37b29739
lang/cxx/gen/AVLMap.hP	file275.bin	bb8bd2e84b99cc8fb7ed6c4e2d6d8b45
lang/cxx/gen/AVLSet.ccP	file274.bin	919d08b847fd7ff60d2634a2594b3e3a
lang/cxx/gen/AVLSet.hP	file273.bin	0700ce4a9abd1e2e2753c825de79ec3d
lang/cxx/gen/AVec.ccP	file278.bin	2a71be886bea218ea0d92394b3e5c4d1
lang/cxx/gen/AVec.hP	file277.bin	5109dbb17fe7d936904633e5a1b0262a
lang/cxx/gen/BSTSet.ccP	file270.bin	5132d90cb25b1231a571fbe46ec98bf6
lang/cxx/gen/BSTSet.hP	file269.bin	12c996367af9eaca33b9ae8d86a077db
lang/cxx/gen/Bag.ccP	file272.bin	5415e2a4103407229dbd9d12c8e75fab
lang/cxx/gen/Bag.hP	file271.bin	81199ac91fcc0501c2968e6f7b289cef
lang/cxx/gen/CHBag.ccP	file268.bin	e2a2ca8be7715e01d7cebdf008eec864
lang/cxx/gen/CHBag.hP	file267.bin	090e95ae36e478d9736252da641eaaae
lang/cxx/gen/CHMap.ccP	file266.bin	04bdbbf6bab4d1e419e4b022ac2a4476
lang/cxx/gen/CHMap.hP	file265.bin	b02265d5c00e2c7664ef4a27196a5eee
lang/cxx/gen/CHNode.ccP	file264.bin	ed7d70f45212d9e6f15412ba07508638
lang/cxx/gen/CHNode.hP	file263.bin	6aadcae8b9a1269d0d88c98841e3a490
lang/cxx/gen/CHSet.ccP	file262.bin	cb0462d39fa95e77206374ad9f270a82
lang/cxx/gen/CHSet.hP	file261.bin	487afce97a0d6f198f9dc10442b72aff
lang/cxx/gen/DLDeque.ccP	file257.bin	5bda7a990e9bf2fbb6e7bc7d26111975
lang/cxx/gen/DLDeque.hP	file256.bin	4a138725a0fa2ee5ffbe687351c72118
lang/cxx/gen/DLList.ccP	file255.bin	f0d688a46e1b6642d21d07bdc3884bef
lang/cxx/gen/DLList.hP	file254.bin	e701799306db9446dc22f85cc8717220
lang/cxx/gen/Deque.ccP	file259.bin	fac35e75751337ea87d9f33ab407d3f4
lang/cxx/gen/Deque.hP	file258.bin	831678e9b0e799a330080c6e8b1ce495
lang/cxx/gen/FPQueue.ccP	file251.bin	316badd51e4f92d032c672954b26c0b4
lang/cxx/gen/FPQueue.hP	file250.bin	030aaee50f54b84ce9c218316097ea38
lang/cxx/gen/FPStack.ccP	file249.bin	4f91df9e4b65b16ea854283d3db144ec
lang/cxx/gen/FPStack.hP	file248.bin	05599d3d2991362885a293ba27bc1d1b
lang/cxx/gen/FPlex.ccP	file253.bin	505f7aa90675c0f28abc2f8bc984fb5d
lang/cxx/gen/FPlex.hP	file252.bin	86a4453e7aa0bcb91ebaf72c034e4eb7
lang/cxx/gen/List.ccP	file245.bin	72af2f4a7cab84dfdfc4883d353709a2
lang/cxx/gen/List.hP	file244.bin	0c520df3cb3b7925a973e90ddb58f73b
lang/cxx/gen/MPlex.ccP	file241.bin	197c3ed220de27b5dc570b2b7eac09b0
lang/cxx/gen/MPlex.hP	file240.bin	858e320cc63797cf743a1003a1386ec9
lang/cxx/gen/Map.ccP	file243.bin	f9a467c2d7e2f2fe7fd49f1b88576f7f
lang/cxx/gen/Map.hP	file242.bin	83206d34a92d6aaa3bc2bc57d5183677
lang/cxx/gen/OSLBag.ccP	file239.bin	0f2ad1082c36a95883843867392c567d
lang/cxx/gen/OSLBag.hP	file238.bin	cf9aebac9e81e9bd54f080980e1207e2
lang/cxx/gen/OSLSet.ccP	file237.bin	46f086f620b33a557ad74ceb805b3aaf
lang/cxx/gen/OSLSet.hP	file236.bin	df43254fade57565cd8ae398818c68aa
lang/cxx/gen/OXPBag.ccP	file235.bin	ebde232d89cfd50685b652f1d0de17bb
lang/cxx/gen/OXPBag.hP	file234.bin	bd1be296c21353597f7d9b599fe7af72
lang/cxx/gen/OXPSet.ccP	file233.bin	0b6daddbc86b1306f826203820ae2f2d
lang/cxx/gen/OXPSet.hP	file232.bin	498084982fc5c5ca2c07974b176c003e
lang/cxx/gen/PHPQ.ccP	file231.bin	1e6d1e4cc5b94916828ed01a65989f00
lang/cxx/gen/PHPQ.hP	file230.bin	d423d9bd046d7314ee708b4a254cf5ba
lang/cxx/gen/PQ.ccP	file227.bin	1bebabd7ef3f054c7a594fa8725c56dc
lang/cxx/gen/PQ.hP	file226.bin	6ebf9bdb912964897c81d918e5b8714c
lang/cxx/gen/PSList.hP	file225.bin	eae055adbbf8ee723aa30bea0827f100
lang/cxx/gen/PVec.hP	file224.bin	575cdcfe45020e87f3fef8b7e8783db7
lang/cxx/gen/Plex.ccP	file229.bin	399eb035f1b230462ceb339262ef7b90
lang/cxx/gen/Plex.hP	file228.bin	6f0946ed1b728b2e77fed83899c04d03
lang/cxx/gen/Queue.ccP	file223.bin	989d228d9b747e315412e04e8f53decc
lang/cxx/gen/Queue.hP	file222.bin	769daf9252c77ca41516d9d208b9cfe9
lang/cxx/gen/RAVLMap.ccP	file221.bin	78503abc901a088e2a17bf7369e05b6c
lang/cxx/gen/RAVLMap.hP	file220.bin	fb04fafea016f3ebd1634ec198dfc4b6
lang/cxx/gen/RPlex.ccP	file219.bin	88dc811bbd2f0fb9a577ddb1ffbfdd0c
lang/cxx/gen/RPlex.hP	file218.bin	5847db9a3093dda990ffec1d948428ba
lang/cxx/gen/SLBag.ccP	file209.bin	c16adb72eda06b158a0c5a08a8877e37
lang/cxx/gen/SLBag.hP	file208.bin	600c0c56e85b05d804489177417dfd72
lang/cxx/gen/SLList.ccP	file207.bin	6c9ba657586f3fec35182ea491799559
lang/cxx/gen/SLList.hP	file206.bin	77e10a31605bda0ef9c9d405f226a154
lang/cxx/gen/SLQueue.ccP	file205.bin	f0141a8ee6997345d557f23540776622
lang/cxx/gen/SLQueue.hP	file204.bin	af4ab2421b4df135cc66d341b3d3d33b
lang/cxx/gen/SLSet.ccP	file203.bin	84b2f7f8fd82624428ebc02b52ba2d4e
lang/cxx/gen/SLSet.hP	file202.bin	5918209dba4772382ef1b24d03cc8446
lang/cxx/gen/SLStack.ccP	file201.bin	a2e4cf408013a66f2478af93bf2c15e2
lang/cxx/gen/SLStack.hP	file200.bin	58cb762144da6080a39b7f33755c8203
lang/cxx/gen/Set.ccP	file217.bin	7f8ca62a6928f4a1e4ae52b93871c1d3
lang/cxx/gen/Set.hP	file216.bin	027aaa91e778c2ad8e5305b11b13cd1f
lang/cxx/gen/SkipBag.ccP	file215.bin	a86a309daaf58a161c994d53732cdabf
lang/cxx/gen/SkipBag.hP	file214.bin	cd94c5fd0de4c2a852c440c9d267a900
lang/cxx/gen/SkipMap.ccP	file213.bin	750b9ce337713b64faf2ab03ddd0a2a4
lang/cxx/gen/SkipMap.hP	file212.bin	09d4e106f30923d8acf0fc55bc3732e9
lang/cxx/gen/SkipSet.ccP	file211.bin	3a4998570288e60b078dcf77f532f0b7
lang/cxx/gen/SkipSet.hP	file210.bin	8479be011460aef6ba9e66bcc18098e9
lang/cxx/gen/SplayBag.ccP	file199.bin	40f19226f3c7bb5fff1ea4085b9cc7f6
lang/cxx/gen/SplayBag.hP	file198.bin	f9ec7038cf2e623c3e520d175b9b6711
lang/cxx/gen/SplayMap.ccP	file197.bin	d7b7758a1a3e351bca3e0d23b0a32dba
lang/cxx/gen/SplayMap.hP	file196.bin	b5d9e1c78ada7055f8a7e4f6a4a84235
lang/cxx/gen/SplayNode.ccP	file195.bin	2a67f414981bed9fb151bc3f7f2a21c4
lang/cxx/gen/SplayNode.hP	file194.bin	e8a6927737ddbb04585e73aaff5d84b7
lang/cxx/gen/SplayPQ.ccP	file193.bin	af65ef43c0c42a868cae1d0daeab1a51
lang/cxx/gen/SplayPQ.hP	file192.bin	c7497f9b9b176c91fe017c20168af985
lang/cxx/gen/SplaySet.ccP	file191.bin	0e6272e2b8276ded492cacff7d8f485e
lang/cxx/gen/SplaySet.hP	file190.bin	6af35b840b02efcaab7853df05f83eeb
lang/cxx/gen/Stack.ccP	file189.bin	ab9385776b5109c343c9e4b1de657ec4
lang/cxx/gen/Stack.hP	file188.bin	d585884c17f1c5623550cc09ac37648c
lang/cxx/gen/VHBag.ccP	file185.bin	9db60863e0c1f96242cbe3b68008a82c
lang/cxx/gen/VHBag.hP	file184.bin	0ff6ba995be46d9573bfa8da97964431
lang/cxx/gen/VHMap.ccP	file183.bin	2585b39ba85b401e4fcd0893f7e26bf7
lang/cxx/gen/VHMap.hP	file182.bin	ea0a2a991abcb3f30a131c97b294dd8d
lang/cxx/gen/VHSet.ccP	file181.bin	d5fc115598053aecf92922c9f62d955b
lang/cxx/gen/VHSet.hP	file180.bin	5dc697bc181b966ae95ed7258587ff16
lang/cxx/gen/VOHSet.ccP	file179.bin	438d229f849d89fdba820f8a6013fa9b
lang/cxx/gen/VOHSet.hP	file178.bin	ca67b2593afcdc3128e26c5dde2258af
lang/cxx/gen/VQueue.ccP	file177.bin	c54f5fc9edc95fd20121a6d2692f096e
lang/cxx/gen/VQueue.hP	file176.bin	195b06f7a776953e4c88e0350ee87355
lang/cxx/gen/VStack.ccP	file175.bin	35354079688e93346b64fd87a36278cf
lang/cxx/gen/VStack.hP	file174.bin	9de7be72a7e5d42bc6855c815cc4564b
lang/cxx/gen/Vec.ccP	file187.bin	d7b5f6fb60653751ad48b3277b1e901b
lang/cxx/gen/Vec.hP	file186.bin	0105c58b535f62370de96682d04fa526
lang/cxx/gen/XPBag.ccP	file173.bin	57d1c2dbafb6b6047fc37f7fd6177c7f
lang/cxx/gen/XPBag.hP	file172.bin	83480c5071ff28d5ecb91fbfc6c281ea
lang/cxx/gen/XPDeque.ccP	file171.bin	4a630719e70817e7e2935af77e37c12a
lang/cxx/gen/XPDeque.hP	file170.bin	d8e8b5c07a8df112b343a7aed1e7fab3
lang/cxx/gen/XPPQ.ccP	file167.bin	a32d9eed2592e50a0532d097f38d90bd
lang/cxx/gen/XPPQ.hP	file166.bin	f9a732d530760def0a7fada9c517f11e
lang/cxx/gen/XPQueue.ccP	file165.bin	771c2b47e46215a2fd455292ec51acec
lang/cxx/gen/XPQueue.hP	file164.bin	fc2c3c48acd154218be3cecfca02ab22
lang/cxx/gen/XPSet.ccP	file163.bin	93fc44deff44ce73f9949c1d60d96a8a
lang/cxx/gen/XPSet.hP	file162.bin	41a8afae8443c44748a780b9cb99055b
lang/cxx/gen/XPStack.ccP	file161.bin	d3da42f662e74d0167f6b2dd68e129e0
lang/cxx/gen/XPStack.hP	file160.bin	f271626b1e4df08a6b60d963f64691c1
lang/cxx/gen/XPlex.ccP	file169.bin	d62474049fce382bd656072de359b898
lang/cxx/gen/XPlex.hP	file168.bin	4224672cb2b5749b911ccbff5d47a85e
lang/cxx/gen/defs.hP	file260.bin	c3e558f7dbf97278ce67fc1cd4f9cec9
lang/cxx/gen/intSList.hP	file247.bin	b75b4d37d6f4a91c5d3c92bf4ecc5ff6
lang/cxx/gen/intVec.hP	file246.bin	cb76e115609a4ddd7bf2006483c37b91
lang/cxx/generic.h	file159.bin	4889ec076c02541f5a96089cfa7f0c42
lang/cxx/getpagesize.h	file156.bin	c5bc122babab75a70a995ff20de2131f
lang/cxx/hash_map	file154.bin	e7b239297f6585bb7c4ecee8c92f9495
lang/cxx/hash_map.h	file153.bin	99a712516f7b3d37e647bf3e5a7b237b
lang/cxx/hash_set	file152.bin	f7cb9029a08bf432fa1fe519bf6b93ec
lang/cxx/hash_set.h	file151.bin	aa9bed463233817d95a8ad2bb866c6da
lang/cxx/hashtable.h	file155.bin	1ac740db90dce321396642952fd9fae2
lang/cxx/header.gcc	file150.bin	c4137bb2512b98fe2bf0dcead2782d8e
lang/cxx/heap.h	file149.bin	7023e65952ef3e8dd003409a4713bd83
lang/cxx/indstream.h	file146.bin	05af55ccd0ce2783bb309d83b1747606
lang/cxx/iolibio.h	file144.bin	35c76bc5dca53af2f13920d1df9e45a7
lang/cxx/iomanip	file143.bin	5967d6335e1b62adf580ca709e6f289e
lang/cxx/iomanip.h	file142.bin	93d977b4b57a47c10ef10f45feeb4ec2
lang/cxx/iosfwd	file141.bin	7be2c89198fb50547c2bd386db19a48e
lang/cxx/iostdio.h	file140.bin	8446cb5563ad934fdff7148b94b9ecc3
lang/cxx/iostream	file139.bin	db02ab11355b31c72cf004d52dd52bb4
lang/cxx/iostream.h	file138.bin	72089983050d263ff8bf4c8ad3575dc2
lang/cxx/istream.h	file116.bin	ffa8d694d7493f6a001dd64b48a02068
lang/cxx/iterator	file136.bin	b88e6a13a669f1da2ddb0e262e6152ae
lang/cxx/iterator.h	file135.bin	0ce1181c35a26b3b5eef79d377d6d7b1
lang/cxx/libc.h	file134.bin	31f7440c917c3cb24fff69fc9e1d08b4
lang/cxx/libio.h	file133.bin	43df22f292ae9e32ce137ca786fe5a3f
lang/cxx/libioP.h	file132.bin	0a87a46a3008edd7bc03b1ab3fef4dff
lang/cxx/list	file131.bin	8506c9f21bb37965c66f8500a6adf902
lang/cxx/list.h	file130.bin	b5f00c30bcc3c329fadaeb096164f935
lang/cxx/map	file128.bin	4faffa9622b4d7b384b38c4d596694a4
lang/cxx/map.h	file127.bin	79980d3c535d8a8b0258e301c8433cd8
lang/cxx/memory	file126.bin	b0b653e1bca97795c63ff8176591aaa4
lang/cxx/minmax.h	file125.bin	3cd1d0516e86519419c09f4a2c35a392
lang/cxx/multimap.h	file123.bin	179929f355c13168cf6f5b65d84d64c1
lang/cxx/multiset.h	file122.bin	9060157f804ac97d966e42c1f5b066bf
lang/cxx/numeric	file119.bin	f24110bb751da1c1a9ecbd67764db0ca
lang/cxx/osfcn.h	file117.bin	d325f3228eab28186ba95fc15c5e8527
lang/cxx/ostream.h	file116.bin	ffa8d694d7493f6a001dd64b48a02068
lang/cxx/pair.h	file115.bin	7f8f7a291de6537603c03671e81a7fb7
lang/cxx/parsestream.h	file114.bin	4c612ad21cafb023578d9e075a2402b9
lang/cxx/pfstream.h	file113.bin	d81255ddfa45ed8274af42616ce3600e
lang/cxx/procbuf.h	file109.bin	4ece1c3abd0e07b21b81d9222ee6cf3d
lang/cxx/pthread_alloc	file108.bin	8b1d05ffdbccdfd12e828312098e6905
lang/cxx/pthread_alloc.h	file107.bin	a195afd8b8f49d00ad7cf63d8b57f0ff
lang/cxx/queue	file106.bin	c021bdd7f405623199eed16fa5ff3270
lang/cxx/rope	file101.bin	199b716afbfb3995318b88acdbcdc13d
lang/cxx/rope.h	file100.bin	3e75de697ee070b462813c82a4b9a257
lang/cxx/ropeimpl.h	file99.bin	5ebc8ce7f567da8a27afbad57c2454b6
lang/cxx/set	file98.bin	5e65483cf513b9535f890848bcfc2595
lang/cxx/set.h	file97.bin	7e7521f6bdfb4bcd9a90e8efb32796ac
lang/cxx/slist	file95.bin	7d51987e1239e53618b2d7ca29cb2e7d
lang/cxx/slist.h	file94.bin	b4360e238a173fbd130370fff736ecdf
lang/cxx/stack	file90.bin	0cbf304c3419d2c913afc403f8fcb74a
lang/cxx/stack.h	file89.bin	d40891b4af4546c58f03420e799a29fc
lang/cxx/std.h	file80.bin	f67c84d7c5f51c4722fcf8813cbcabf7
lang/cxx/std/bastring.cc	file88.bin	988a08d1b95214cfd031c826509da0bd
lang/cxx/std/bastring.h	file87.bin	e8f26c054e6757a6ee6ae1f68609bc0c
lang/cxx/std/complext.cc	file86.bin	656d002e7b0da4293ba4dc633b917008
lang/cxx/std/complext.h	file85.bin	8765052b1b5c83581ee1db18c871b3c5
lang/cxx/std/dcomplex.h	file84.bin	e2f9c328ebe6b17f21c3c66f0c74fe30
lang/cxx/std/fcomplex.h	file83.bin	a298be6e96cd35947dad71e1ff4da725
lang/cxx/std/ldcomplex.h	file82.bin	e6fbe5091de796c7d3cf74e9d58b72f8
lang/cxx/std/straits.h	file81.bin	2bb0febba16f5e1eff1c1b8566b228f3
lang/cxx/stdexcept	file79.bin	d81099e8f944e42bb4325ae505346825
lang/cxx/stdiostream.h	file78.bin	0ea0a71f87f0c8014972f1af04a8ad44
lang/cxx/stl.h	file77.bin	09024ef0617a307ac5f980e7b64b3223
lang/cxx/stl_algo.h	file71.bin	52b8446889df60db5b804ee6ec0a6d59
lang/cxx/stl_alloc.h	file70.bin	83e8ce3cf3e0df7fd894c32f0b2c4bfb
lang/cxx/stl_bvector.h	file69.bin	e719e1bb087b5cbc3798f2cabec2721d
lang/cxx/stl_config.h	file68.bin	69775ca37d5ef8e965bc5dd00ac044cb
lang/cxx/stl_construct.h	file67.bin	343a6bd6aa20069e8915fc9c8f644c05
lang/cxx/stl_deque.h	file66.bin	522a36b8ef28c1043fa4ee37aa0844c5
lang/cxx/stl_function.h	file65.bin	fbf5faff129625c1daf0067dcb523556
lang/cxx/stl_hash_fun.h	file64.bin	2a7133f004bfedc291be750a18afd568
lang/cxx/stl_heap.h	file63.bin	5fc63ae221b39fa3b052d0b22ebf73ed
lang/cxx/stl_iterator.h	file62.bin	7760a2bb8e0359ea4bafe20dcd5ef518
lang/cxx/stl_list.h	file61.bin	012a728748a3c94cccdb242f6e655f02
lang/cxx/stl_map.h	file60.bin	f26806efd22e00d03f9d55e0bd6ef628
lang/cxx/stl_multimap.h	file59.bin	8fe2ef4596d96e39475fcc7685e6cd14
lang/cxx/stl_numeric.h	file58.bin	86f6c00cda960b5ecb414a38947115fa
lang/cxx/stl_pair.h	file57.bin	b13cea882618f08bbb2e09a9a09f22e6
lang/cxx/stl_queue.h	file56.bin	d63d48d97fe81113caff301e865026eb
lang/cxx/stl_raw_storage_iter.h	file55.bin	65d5560c41f9a8a235f07268f148c74a
lang/cxx/stl_relops.h	file54.bin	382d3eb442f78b054b200d4bd242ae64
lang/cxx/stl_rope.h	file53.bin	d6b3cc2acb8d4c792bd26e1b723c0cca
lang/cxx/stl_set.h	file52.bin	6a8293061c41fe4c24b8a6dc238acaa6
lang/cxx/stl_slist.h	file51.bin	ea3fd647c9c75b301b91f99e17737545
lang/cxx/stl_stack.h	file50.bin	8760c4d73f1467d77692b218f9a8b923
lang/cxx/stl_tempbuf.h	file49.bin	05d3386c88cc35cbe8da73b833c4da22
lang/cxx/stl_tree.h	file48.bin	288b1ae8f9bc6c7e8b412e2c287e7562
lang/cxx/stl_uninitialized.h	file47.bin	c6509174feced3d0ba5f94e64a79b328
lang/cxx/stl_vector.h	file46.bin	68275f7b2ca972bc5e792f498cd5fdfe
lang/cxx/stlalgobase.h	file76.bin	61b52ed3d9e63b3e3c33a7d4a72ea8d6
lang/cxx/stlhashmap.h	file75.bin	6175c5b48161355dabf0e2d91338ee80
lang/cxx/stlhashset.h	file74.bin	1cf25add5e33350e6d39c719b16cec1a
lang/cxx/stlhashtable.h	file73.bin	b05d4c6392b300b5a6341313d2b3d0a1
lang/cxx/stlmultiset.h	file72.bin	eedf57deeb32a7bd55e02e67c62b1a3e
lang/cxx/strclass.h	file45.bin	617ee4c8652cecb590061a67db117de6
lang/cxx/stream.h	file44.bin	e28e80ff3212d669fbdb9e97fc0f45de
lang/cxx/streambuf.h	file43.bin	4780ccc65d2e3d2f9f8f027f4ebe18a1
lang/cxx/strfile.h	file42.bin	c1459f891fdfda388ebbd5cd120ce8d4
lang/cxx/string	file41.bin	342319fc3d100b67519f9574076259c5
lang/cxx/strstream	file40.bin	031565b56fa998765b1d4d35883eb97b
lang/cxx/strstream.h	file39.bin	55055af71d379efeedf441c89c4be71d
lang/cxx/swap.h	file38.bin	a67d148783b8257b97601a1c518bd84a
lang/cxx/sysent.h	file37.bin	90e8bae17c5510f4458ec4d5caf6f990
lang/cxx/tempbuf.h	file36.bin	9641382273f1f6a6f77cb8acf9b38832
lang/cxx/tree.h	file35.bin	6abc82450a039a91750c2d6ed1de0ee3
lang/cxx/type_traits.h	file33.bin	9538d91f6407852e38fc42be8dc487a0
lang/cxx/typemacros.h	file34.bin	605914e529e520881f48544f359e5bf4
lang/cxx/utility	file31.bin	1f43892ec24174561cee10b114893e38
lang/cxx/vector	file30.bin	1a31c371e9ff0d3bdee3fe22eb263e1a
lang/cxx/vector.h	file29.bin	2eb069dc05e516e75e7591205b6e6ffa
lib/gcc-lib/djgpp/2.81/cc1.exe	file1014.bin	bdc859c81e4b994775793649bf411b3a
lib/gcc-lib/djgpp/2.81/cc1plus.exe	file22.bin	08616515bd2aac6e8d2906274406d8c7
lib/gcc-lib/djgpp/2.81/cpp.exe	file1015.bin	60cfa0b43ad07391dd5ef02e7b6152b6
lib/gcc-lib/djgpp/2.81/crtf.o	file1017.bin	c21687f126f78cdbd63361710aa2b0a6
lib/gcc-lib/djgpp/2.81/include/exception	file21.bin	40b2f6eba98e2c41b86bae6fec597593
lib/gcc-lib/djgpp/2.81/include/math.h	file1020.bin	d467dae66db65ef27bc44e1f9c60d3a3
lib/gcc-lib/djgpp/2.81/include/new	file20.bin	5b2f45500dc41f87578a1935c359107e
lib/gcc-lib/djgpp/2.81/include/new.h	file19.bin	03bd14b2f2e48214897112838f2e7f42
lib/gcc-lib/djgpp/2.81/libgcc.a	file1024.bin	5c7094e9b5910744d1cefc68c1d783ef
lib/libgpp.a	file18.bin	b62ad82e25c9f027e7feec78f674e7dc
lib/libstdcxx.a	file17.bin	3f3ef502365d5643ff440159d39045c8
MANIFEST
python3 - <<'PY'
import hashlib, os, shutil, sys
root = os.environ['GITHUB_WORKSPACE']
ext = os.path.join(root, 'toolchain', 'scitech')
dst = os.path.join(root, 'toolchain', 'djgpp')
n = 0
with open(os.path.join(root, 'ags_toolchain_manifest.tsv'), encoding='utf-8') as fh:
    for line in fh:
        line = line.rstrip('\n')
        if not line.strip():
            continue
        path, srcname, want = line.split('\t')
        sp = os.path.join(ext, srcname)
        got = hashlib.md5(open(sp, 'rb').read()).hexdigest()
        if got != want:
            sys.exit('manifest md5 mismatch: %s <- %s (%s != %s)' % (path, srcname, got, want))
        dp = os.path.join(dst, path)
        parent = os.path.dirname(dp)
        if parent:
            os.makedirs(parent, exist_ok=True)
        shutil.copyfile(sp, dp)
        n += 1
print('installed %d files from the SciTech installer' % n)
PY
cp "$ROOT/toolchain/djgpp/bin/gxx.exe" "$ROOT/toolchain/djgpp/bin/g++.exe"
cp "$ROOT/toolchain/djgpp/bin/gcc.exe" "$ROOT/toolchain/djgpp/bin/cc.exe"
cd "$ROOT/toolchain/djgpp"
sha256sum -c <<'KEYS'
aa8f165d510ee76cd00ee2a84841434577e9ba814d88755f421bf9fc98145242  bin/g++.exe
b631a1b62b044b2d3a9455559050cfe645d90e9d16ae2fcadcc1348e79a7e262  bin/gcc.exe
6146333d47a0ca534c93119bdbd45f49b87eb087d55723cc1f1b62337d8192ba  bin/make.exe
792dd22402b3021906098bf318246b95b1f9ca4916581a75bd316f1daa30ebd4  bin/as.exe
2770ec917e37f9b169ebce8297f52d476aaeffa6c5d07407885034d30405492a  bin/ld.exe
98852f19f4262b18fa8056404db83f918295f7e1cb75f16f149939939f90a782  lib/libstdcxx.a
387957c9b83b48213423eff886f7e71fff04661f7b33c40f22bd1e6eb4aaf12b  lib/libgpp.a
4b2205336925576393bb657fe279886a22a91c051e034364ef7021d5c2dfe7a8  lib/gcc-lib/djgpp/2.81/cc1plus.exe
b23326586c37423e0da5ddec379906041bac25c626132418c87b50c7e457ad37  lib/gcc-lib/djgpp/2.81/cc1.exe
e8af41780c2116a9f10de61e721761e2d567a70ed58f97b9e8ed722efc0bc0c9  djgpp.env
KEYS
rm -rf "$ROOT/toolchain/scitech" "$ROOT/exwise-src" "$DL"
du -sh "$ROOT/toolchain/djgpp" "$ROOT/toolchain/dosbox"
