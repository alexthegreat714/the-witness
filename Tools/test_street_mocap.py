"""Check the decoded bank and play mixed queries without a GPU or editor."""
from test_banks import run_suite


def test_mocap():
    run_suite("street_mocap_test")


if __name__ == "__main__":
    test_mocap()
