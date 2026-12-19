/*
 * Copyright 2026, Andrea Bernardi.
 * Copyright 2026, SkeiWallet contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "ReceiptWriter.h"

#include <Application.h>
#include <Catalog.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <fs_index.h>
#include <Message.h>
#include <Mime.h>
#include <NodeInfo.h>
#include <Path.h>
#include <Resources.h>

#include <time.h>

#include "Formatting.h"
#include "Payto.h"
#include "Receipts.h"
#include "WalletMessages.h"


#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "ReceiptWriter"


const char* kReceiptMimeType = "application/x-vnd.SkeiWallet-receipt";

const char* kReceiptAttrWhen = "SKEI:when";
const char* kReceiptAttrAmount = "SKEI:amount";
const char* kReceiptAttrCurrency = "SKEI:currency";
const char* kReceiptAttrType = "SKEI:type";
const char* kReceiptAttrCounterpart = "SKEI:counterpart";
const char* kReceiptAttrDescription = "SKEI:description";
const char* kReceiptAttrTransaction = "SKEI:transaction";


// The query parser reads a time as int32 or int64 by its size, so the
// index must have the size of time_t.
static const type_code kTimeIndexType
	= sizeof(time_t) == sizeof(int64) ? B_INT64_TYPE : B_INT32_TYPE;


static void
AddColumn(BMessage& info, const char* name, const char* publicName,
	type_code type, int32 width, int32 alignment = B_ALIGN_LEFT)
{
	info.AddString("attr:name", name);
	info.AddString("attr:public_name", publicName);
	info.AddInt32("attr:type", type);
	info.AddBool("attr:viewable", true);
	info.AddBool("attr:editable", false);
	info.AddBool("attr:extra", false);
	info.AddInt32("attr:width", width);
	info.AddInt32("attr:alignment", alignment);
}


static status_t
WriteStringAttr(BNode& node, const char* name, const std::string& value)
{
	ssize_t written = node.WriteAttr(name, B_STRING_TYPE, 0, value.c_str(),
		value.size() + 1);
	return written < 0 ? static_cast<status_t>(written) : B_OK;
}


ReceiptWriter::ReceiptWriter()
	:
	fPrepared(false)
{
}


void
ReceiptWriter::SetFolder(const BString& folder)
{
	if (folder == fFolder)
		return;
	fFolder = folder;
	fPrepared = false;
	fKnownIds.clear();
}


/*static*/ status_t
ReceiptWriter::InstallType()
{
	BMimeType mime(kReceiptMimeType);
	status_t status = mime.InitCheck();
	if (status != B_OK)
		return status;
	if (mime.IsInstalled())
		return B_OK;

	status = mime.Install();
	if (status != B_OK)
		return status;
	mime.SetShortDescription(B_TRANSLATE("Taler receipt"));
	mime.SetLongDescription(B_TRANSLATE("A GNU Taler transaction saved by "
		"SkeiWallet"));
	mime.SetPreferredApp(kAppSignature);

	BMessage info;
	AddColumn(info, kReceiptAttrWhen, B_TRANSLATE("Date"), B_TIME_TYPE, 130);
	AddColumn(info, kReceiptAttrType, B_TRANSLATE("Type"), B_STRING_TYPE,
		100);
	AddColumn(info, kReceiptAttrCounterpart, B_TRANSLATE("From or to"),
		B_STRING_TYPE, 150);
	AddColumn(info, kReceiptAttrDescription, B_TRANSLATE("Description"),
		B_STRING_TYPE, 180);
	AddColumn(info, kReceiptAttrAmount, B_TRANSLATE("Amount"), B_DOUBLE_TYPE,
		80, B_ALIGN_RIGHT);
	AddColumn(info, kReceiptAttrCurrency, B_TRANSLATE("Currency"),
		B_STRING_TYPE, 70);
	mime.SetAttrInfo(&info);

	// the application's icon
	BResources* resources = BApplication::AppResources();
	size_t size = 0;
	const void* icon = resources != NULL
		? resources->LoadResource(B_VECTOR_ICON_TYPE, "BEOS:ICON", &size)
		: NULL;
	if (icon != NULL && size > 0)
		mime.SetIcon(static_cast<const uint8*>(icon), size);
	return B_OK;
}


status_t
ReceiptWriter::_Prepare()
{
	if (fPrepared)
		return B_OK;
	if (fFolder.IsEmpty())
		return B_BAD_VALUE;

	status_t status = create_directory(fFolder.String(), 0700);
	if (status != B_OK)
		return status;
	BDirectory directory(fFolder.String());
	status = directory.InitCheck();
	if (status != B_OK)
		return status;

	// the volume needs the indices for Tracker's queries; they exist
	// already after the first time (B_FILE_EXISTS)
	node_ref folderRef;
	directory.GetNodeRef(&folderRef);
	dev_t device = folderRef.device;
	fs_create_index(device, kReceiptAttrWhen, kTimeIndexType, 0);
	fs_create_index(device, kReceiptAttrAmount, B_DOUBLE_TYPE, 0);
	fs_create_index(device, kReceiptAttrCurrency, B_STRING_TYPE, 0);
	fs_create_index(device, kReceiptAttrType, B_STRING_TYPE, 0);
	fs_create_index(device, kReceiptAttrCounterpart, B_STRING_TYPE, 0);
	fs_create_index(device, kReceiptAttrDescription, B_STRING_TYPE, 0);
	fs_create_index(device, kReceiptAttrTransaction, B_STRING_TYPE, 0);

	// the receipts already there, whatever their names (the user may
	// have renamed them, or the language changed)
	fKnownIds.clear();
	BEntry entry;
	while (directory.GetNextEntry(&entry) == B_OK) {
		BNode node(&entry);
		BString id;
		if (node.InitCheck() == B_OK
			&& node.ReadAttrString(kReceiptAttrTransaction, &id) == B_OK
			&& !id.IsEmpty()) {
			fKnownIds.insert(id.String());
		}
	}
	fPrepared = true;
	return B_OK;
}


status_t
ReceiptWriter::Write(const TransactionSummary& transaction, bool* _written)
{
	if (_written != NULL)
		*_written = false;
	if (!WantsReceipt(transaction))
		return B_OK;
	status_t status = _Prepare();
	if (status != B_OK)
		return status;
	if (fKnownIds.count(transaction.transactionId) != 0)
		return B_OK;

	BString typeLabel(TransactionTypeLabel(transaction.type));
	BPath path(fFolder.String(),
		ReceiptFileName(transaction, typeLabel.String()).c_str());
	status = path.InitCheck();
	if (status != B_OK)
		return status;

	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_FAIL_IF_EXISTS);
	status = file.InitCheck();
	if (status == B_FILE_EXISTS) {
		// a receipt of this transaction without the id attribute: keep it
		fKnownIds.insert(transaction.transactionId);
		return B_OK;
	}
	if (status != B_OK)
		return status;
	// a purchase history: for the user only
	file.SetPermissions(0600);

	// the text, for reading or printing it anywhere
	const Amount& amount = transaction.amountEffective.IsZero()
		? transaction.amountRaw : transaction.amountEffective;
	std::string counterpart = ReceiptCounterpart(transaction);
	BString text;
	text << typeLabel << "\n\n";
	if (transaction.timestamp > 0) {
		text << B_TRANSLATE("Date:") << " "
			<< FormatDateTime(static_cast<time_t>(transaction.timestamp))
			<< "\n";
	}
	if (!transaction.merchant.empty()) {
		text << B_TRANSLATE("Merchant:") << " "
			<< transaction.merchant.c_str() << "\n";
	}
	if (!transaction.description.empty()) {
		text << B_TRANSLATE("Description:") << " "
			<< transaction.description.c_str() << "\n";
	}
	if (!transaction.targetPayto.empty()) {
		text << B_TRANSLATE("To account:") << " "
			<< PaytoDisplayName(transaction.targetPayto).c_str() << "\n";
	}
	if (!transaction.exchangeBaseUrl.empty()) {
		text << B_TRANSLATE("Exchange:") << " "
			<< HostOf(transaction.exchangeBaseUrl) << "\n";
	}
	text << "\n" << B_TRANSLATE("Amount:") << " "
		<< FormatAmount(transaction.amountRaw) << "\n";
	Amount fees;
	bool haveFees = transaction.incoming
		? Amount::Subtract(transaction.amountRaw, transaction.amountEffective,
			fees)
		: Amount::Subtract(transaction.amountEffective, transaction.amountRaw,
			fees);
	if (haveFees && !fees.IsZero())
		text << B_TRANSLATE("Fees:") << " " << FormatAmount(fees) << "\n";
	text << (transaction.incoming ? B_TRANSLATE("Received:")
			: B_TRANSLATE("Charged:"))
		<< " " << FormatAmount(amount) << "\n\n"
		<< B_TRANSLATE("Transaction ID:") << " "
		<< transaction.transactionId.c_str() << "\n";
	ssize_t written = file.Write(text.String(), text.Length());
	if (written < 0)
		status = static_cast<status_t>(written);

	// the attributes Tracker shows and searches
	if (status == B_OK) {
		time_t when = static_cast<time_t>(transaction.timestamp);
		double value = ReceiptValue(transaction);
		if (file.WriteAttr(kReceiptAttrWhen, B_TIME_TYPE, 0, &when,
				sizeof(when)) < 0
			|| file.WriteAttr(kReceiptAttrAmount, B_DOUBLE_TYPE, 0, &value,
				sizeof(value)) < 0) {
			status = B_ERROR;
		}
	}
	if (status == B_OK)
		status = WriteStringAttr(file, kReceiptAttrCurrency, amount.Currency());
	if (status == B_OK)
		status = WriteStringAttr(file, kReceiptAttrType, typeLabel.String());
	if (status == B_OK)
		status = WriteStringAttr(file, kReceiptAttrCounterpart, counterpart);
	if (status == B_OK) {
		status = WriteStringAttr(file, kReceiptAttrDescription,
			transaction.description);
	}
	if (status == B_OK) {
		status = WriteStringAttr(file, kReceiptAttrTransaction,
			transaction.transactionId);
	}
	if (status == B_OK) {
		BNodeInfo info(&file);
		status = info.SetType(kReceiptMimeType);
	}
	if (status != B_OK) {
		// no half receipt: the next attempt writes it again
		file.Unset();
		BEntry(path.Path()).Remove();
		return status;
	}

	fKnownIds.insert(transaction.transactionId);
	if (_written != NULL)
		*_written = true;
	return B_OK;
}
