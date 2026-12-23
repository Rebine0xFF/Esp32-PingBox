#pragma once
#include <Arduino.h>

// ============================================================
//  Ntfy Notifier: sends a call message to ntfy.sh and detects
//  acknowledgment via a dedicated ack topic.
//
//  The "meal is now" ping is NOT sent when the countdown hits
//  zero. It is armed with ntfy's delayed delivery at the moment
//  the manual send succeeds, then cancelled or replaced if the
//  user pauses, updates, or trips the emergency switch.
// ============================================================

enum class NtfyServerStatus { PAUSED, OK, ERROR };
enum class NtfyEmergencyStatus { SENDING, SENT, FAILED };

void ntfyNotifierInit();

// Queues a call message + ack action. duration_minutes >= 1 also arms
// (or replaces) the delayed reminder. duration 0 is an immediate call:
// no reminder is armed. Returns false only if a send is already queued.
bool ntfySendCallMessage(int duration_minutes, int current_hour, int current_minute, bool isUpdate);

// Queues a distinctive emergency alert. No ack tracking.
// Also cancels any armed meal reminder.
bool ntfySendEmergencyMessage(int current_hour, int current_minute);

// Drops the armed meal reminder. Always accepted. A send queued
// afterwards replaces the reminder and clears this request.
void ntfyCancelReadyMessage();

// Starts or extends the ack listen window so the delayed "meal is now"
// notification can be acknowledged. Does not publish anything.
void ntfyListenForReadyAck();

// Checks if an ACK was received since last call, and clears the flag.
// Safe to call from the main UI thread.
bool ntfyCheckAndClearAck();

NtfyServerStatus ntfyGetServerStatus();

// True while the background worker is running a network operation, or has
// one queued. Used to avoid flash writes (NVS) during network activity.
bool ntfyIsBusy();

// Outcome of the latest emergency alert.
NtfyEmergencyStatus ntfyGetEmergencyStatus();

// True while a reminder cancellation is queued or still has to be retried.
bool ntfyHasPendingCancel();