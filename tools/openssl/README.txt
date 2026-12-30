How openssl35_src.zip was made (only needed to refresh it, not to build):
1. git clone --branch openssl-3.5.9 https://github.com/openssl/openssl
2. CONFIGURE_INSIST=1 perl Configure VC-WIN32 no-asm no-shared no-tests no-apps no-docs no-module no-engine no-dso no-comp no-legacy no-quic no-ssl3 no-weak-ssl-ciphers no-uplink
3. python3 gen.py        (runs the generator rules for headers and generated .c files)
4. perl -I. src.pl > /tmp/srclist.txt   (lists the sources for libcrypto and libssl)
5. python3 pkg.py        (copies the tree, writes the cl response files)
Paths inside the scripts assume the clone is /tmp/ossl.
