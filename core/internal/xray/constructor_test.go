package xray

import (
	"os"
	"testing"
)

func TestCheckXrayConfigLeavesProcessEnvironmentAlone(t *testing.T) {
	const key = "THRONE_XRAY_CONFIG_CHECK_TEST"
	t.Setenv(key, "before")
	const config = `{
	  "env": {"THRONE_XRAY_CONFIG_CHECK_TEST": "after"},
	  "outbounds": [{"protocol": "freedom"}]
	}`
	if err := CheckXrayConfig(config); err != nil {
		t.Fatal(err)
	}
	if got := os.Getenv(key); got != "before" {
		t.Fatalf("config check changed the environment to %q", got)
	}
}

func TestCheckXrayConfigRejectsUnknownProtocol(t *testing.T) {
	const config = `{"outbounds":[{"protocol":"unknown-test-protocol"}]}`
	if err := CheckXrayConfig(config); err == nil {
		t.Fatal("expected an error for an unknown Xray protocol")
	}
}
