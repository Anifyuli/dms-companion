# SRPM generator for Copr SCM builds (method: make_srpm).
# Copr runs: make -f .copr/Makefile srpm outdir=<dir> spec=<path>
# inside a mock chroot with network access and root privileges.
# Copr passes whatever spec path it detected; ignore it and always use
# packaging/dms-companion.spec, the tarball variant this flow needs.

VERSION := $(shell grep -oP '^VERSION \?= \s*\K\S+' Makefile)

srpm:
	dnf -y install rpm-build
	tar --exclude=.git --exclude=__pycache__ --exclude='*.pyc' \
	    -czf /tmp/dms-companion-$(VERSION).tar.gz \
	    --transform 's,^\.,dms-companion-$(VERSION),' .
	mkdir -p rpmbuild/SOURCES rpmbuild/SPECS
	cp /tmp/dms-companion-$(VERSION).tar.gz rpmbuild/SOURCES/
	sed 's/^Version:.*/Version:        $(VERSION)/' packaging/dms-companion.spec \
	    > rpmbuild/SPECS/dms-companion.spec
	rpmbuild -D"_topdir $(CURDIR)/rpmbuild" -D"_srcrpmdir $(outdir)" \
	    -bs rpmbuild/SPECS/dms-companion.spec
