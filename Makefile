.PHONY: build-switch run-switch build-vita run-vita send-vita vpksend-vita build-psp build-psp-dev deploy-psp

build-switch:
	bash scripts/dev/build-switch.sh

run-switch:
	@if [ -z "$(SWITCH_IP)" ]; then \
		echo "Usage: make run-switch SWITCH_IP=<switch-ip>" >&2; \
		exit 2; \
	fi
	bash scripts/dev/run-switch.sh "$(SWITCH_IP)"

build-vita:
	bash scripts/dev/build-vita.sh

run-vita:
	@if [ -z "$(VITA_IP)" ]; then \
		echo "Usage: make run-vita VITA_IP=<vita-ip>" >&2; \
		exit 2; \
	fi
	bash scripts/dev/run-vita.sh "$(VITA_IP)" launch

send-vita:
	@if [ -z "$(VITA_IP)" ]; then \
		echo "Usage: make send-vita VITA_IP=<vita-ip>" >&2; \
		exit 2; \
	fi
	bash scripts/dev/run-vita.sh "$(VITA_IP)" send

vpksend-vita:
	@if [ -z "$(VITA_IP)" ]; then \
		echo "Usage: make vpksend-vita VITA_IP=<vita-ip>" >&2; \
		exit 2; \
	fi
	bash scripts/dev/run-vita.sh "$(VITA_IP)" vpksend

build-psp:
	bash scripts/dev/build-psp.sh

build-psp-dev:
	ODA_PSP_DEV_SERVER=ON bash scripts/dev/build-psp.sh

deploy-psp: build-psp-dev
	@if [ -z "$(PSP_IP)" ]; then \
		echo "Usage: make deploy-psp PSP_IP=<psp-ip>" >&2; \
		exit 2; \
	fi
	python3 scripts/dev/psp-ctl.py "$(PSP_IP)" deploy out/psp/EBOOT.PBP
