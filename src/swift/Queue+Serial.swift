//===----------------------------------------------------------------------===//
//
// This source file is part of the Swift.org open source project
//
// Copyright (c) 2026 Apple Inc. and the Swift project authors
// Licensed under Apache License v2.0 with Runtime Library Exception
//
// See https://swift.org/LICENSE.txt for license information
// See https://swift.org/CONTRIBUTORS.txt for the list of Swift project authors
//
//===----------------------------------------------------------------------===//

// On Darwin, DispatchSerialQueue is an ObjC subclass of DispatchQueue
// imported via DISPATCH_DECL_SUBCLASS. On non-Darwin platforms that macro
// collapses to dispatch_queue_t, so the Swift overlay synthesizes the
// subclass here for API parity with Darwin

#if compiler(>=5.9)

import CDispatch
@_implementationOnly import _DispatchOverlayShims

public class DispatchSerialQueue: DispatchQueue, @unchecked Sendable {
	// No custom initializer: DispatchSerialQueue inherits DispatchQueue's
	// designated and convenience initializers. This mirrors the Darwin
	// overlay where the subclass is imported from ObjC without a Swift
	// initializer extension of its own
}

extension DispatchSerialQueue: SerialExecutor {
	public func enqueue(_ job: consuming ExecutorJob) {
		let unownedJob = UnownedJob(job)
		let executor = asUnownedSerialExecutor()
		async {
			unownedJob.runSynchronously(on: executor)
		}
	}

	public func asUnownedSerialExecutor() -> UnownedSerialExecutor {
		return UnownedSerialExecutor(ordinary: self)
	}

	public func checkIsolated() {
		dispatchPrecondition(condition: .onQueue(self))
	}

	@available(macOS 16.0, iOS 19.0, tvOS 19.0, watchOS 12.0, *)
	public func isIsolatingCurrentContext() -> Bool? {
		_swift_dispatch_verify_current_queue_4swiftonly(self.__wrapped)
	}
}

#if compiler(>=6.0)
extension DispatchQueue: TaskExecutor {
	// Use the older UnownedJob-based enqueue signature for TaskExecutor.
	// DispatchSerialQueue inherits this class and also conforms to
	// SerialExecutor with enqueue(_:consuming ExecutorJob). If both used
	// the same signature, Swift would refuse the subclass conformance
	// because methods declared in extensions can not be overridden
	public func enqueue(_ job: UnownedJob) {
		let executor = asUnownedTaskExecutor()
		async {
			job.runSynchronously(on: executor)
		}
	}

	public func asUnownedTaskExecutor() -> UnownedTaskExecutor {
		return UnownedTaskExecutor(ordinary: self)
	}
}
#endif // compiler(>=6.0)

#endif // compiler(>=5.9)
