ARDUINO_CLI ?= arduino-cli

.PHONY: firmware cart check
firmware: cart
	python3 build_esp.py --arduino-cli "$(ARDUINO_CLI)"

cart:
	python3 build_cart.py --publish

check:
	python3 -m unittest discover -s tests -p test_dump_helpers.py -v
	python3 build_cart.py
