/*
 * Copyright (c) 2025 Apple Inc. All rights reserved.
 *
 * @APPLE_APACHE_LICENSE_HEADER_START@
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * @APPLE_APACHE_LICENSE_HEADER_END@
 */

#include <dispatch/dispatch.h>
#include <dispatch/private.h>
#include <stdio.h>
#include <stdlib.h>

#include <bsdtests.h>
#include "dispatch_test.h"

int
main(void)
{
	dispatch_test_start("dispatch_verify_current_queue_4swiftonly");

	dispatch_queue_t q = dispatch_queue_create(
			"com.apple.testing.verify_current_queue", NULL);
	test_ptr_notnull("dispatch_queue_create", q);

	// Off-queue: main thread is not draining q.
	test_long("off-queue returns false",
			dispatch_verify_current_queue_4swiftonly(q), false);

	dispatch_group_t g = dispatch_group_create();

	// On-queue: from a block draining q, verify(q) is true and verify of
	// an unrelated queue is false.
	dispatch_queue_t other = dispatch_queue_create(
			"com.apple.testing.verify_current_queue.other", NULL);
	dispatch_group_async(g, q, ^{
		test_long("on-queue: same queue returns true",
				dispatch_verify_current_queue_4swiftonly(q), true);
		test_long("on-queue: unrelated queue returns false",
				dispatch_verify_current_queue_4swiftonly(other), false);
	});

	// Targeted queues: a block running on inner_q (which targets outer_q)
	// should report true for both inner_q (drain-locked) and outer_q
	// (found via the thread frame chain).
	dispatch_queue_t outer_q = dispatch_queue_create(
			"com.apple.testing.verify_current_queue.outer", NULL);
	dispatch_queue_t inner_q = dispatch_queue_create_with_target(
			"com.apple.testing.verify_current_queue.inner", NULL, outer_q);
	dispatch_group_async(g, inner_q, ^{
		test_long("inner: inner queue returns true",
				dispatch_verify_current_queue_4swiftonly(inner_q), true);
		test_long("inner: target (outer) queue returns true",
				dispatch_verify_current_queue_4swiftonly(outer_q), true);
		test_long("inner: unrelated queue returns false",
				dispatch_verify_current_queue_4swiftonly(q), false);
	});

	test_group_wait(g);
	dispatch_release(g);
	dispatch_release(inner_q);
	dispatch_release(outer_q);
	dispatch_release(other);
	dispatch_release(q);

	test_stop();
	return 0;
}
