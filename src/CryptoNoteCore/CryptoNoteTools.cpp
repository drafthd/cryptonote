// Copyright (c) 2011-2016 The Cryptonote developers
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "CryptoNoteTools.h"
#include "CryptoNoteFormatUtils.h"
#include "CryptoNoteConfig.h"
#include "CryptoNoteCore/IBlock.h"
#include "CryptoNoteCore/ICore.h"
#include "CryptoNoteProtocol/CryptoNoteProtocolDefinitions.h"
#include "INode.h"

namespace CryptoNote {
template<>
bool toBinaryArray(const BinaryArray& object, BinaryArray& binaryArray) {
  try {
    Common::VectorOutputStream stream(binaryArray);
    BinaryOutputStreamSerializer serializer(stream);
    std::string oldBlob = Common::asString(object);
    serializer(oldBlob, "");
  } catch (std::exception&) {
    return false;
  }

  return true;
}

void getBinaryArrayHash(const BinaryArray& binaryArray, Crypto::Hash& hash) {
  cn_fast_hash(binaryArray.data(), binaryArray.size(), hash);
}

Crypto::Hash getBinaryArrayHash(const BinaryArray& binaryArray) {
  Crypto::Hash hash;
  getBinaryArrayHash(binaryArray, hash);
  return hash;
}

uint64_t getInputAmount(const Transaction& transaction) {
  uint64_t amount = 0;
  for (auto& input : transaction.inputs) {
    if (input.type() == typeid(KeyInput)) {
      amount += boost::get<KeyInput>(input).amount;
    } else if (input.type() == typeid(MultisignatureInput)) {
      amount += boost::get<MultisignatureInput>(input).amount;
    }
  }

  return amount;
}

std::vector<uint64_t> getInputsAmounts(const Transaction& transaction) {
  std::vector<uint64_t> inputsAmounts;
  inputsAmounts.reserve(transaction.inputs.size());

  for (auto& input: transaction.inputs) {
    if (input.type() == typeid(KeyInput)) {
      inputsAmounts.push_back(boost::get<KeyInput>(input).amount);
    } else if (input.type() == typeid(MultisignatureInput)) {
      inputsAmounts.push_back(boost::get<MultisignatureInput>(input).amount);
    }
  }

  return inputsAmounts;
}

uint64_t getOutputAmount(const Transaction& transaction) {
  uint64_t amount = 0;
  for (auto& output : transaction.outputs) {
    amount += output.amount;
  }

  return amount;
}

void decomposeAmount(uint64_t amount, uint64_t dustThreshold, std::vector<uint64_t>& decomposedAmounts) {
  decompose_amount_into_digits(amount, dustThreshold,
    [&](uint64_t amount) {
    decomposedAmounts.push_back(amount);
  },
    [&](uint64_t dust) {
    decomposedAmounts.push_back(dust);
  }
  );
}

bool convertBlockShortInfoToBlockShortEntry(const BlockShortInfo& bsi, BlockShortEntry& entry) {
  entry.blockHash = bsi.blockId;
  entry.hasBlock = false;

  if (!bsi.block.empty()) {
    if (!fromBinaryArray(entry.block, Common::asBinaryArray(bsi.block))) {
      return false;
    }
    entry.hasBlock = true;
  }

  for (const auto& txp : bsi.txPrefixes) {
    TransactionShortInfo tsi;
    tsi.txId = txp.txHash;
    tsi.txPrefix = txp.txPrefix;
    entry.txsShortInfo.push_back(std::move(tsi));
  }

  return true;
}

std::error_code convertBlockShortInfosToBlockShortEntries(
    const std::vector<BlockShortInfo>& items,
    std::vector<BlockShortEntry>& newBlocks) {
  for (const auto& item : items) {
    BlockShortEntry bse;
    if (!convertBlockShortInfoToBlockShortEntry(item, bse)) {
      return std::make_error_code(std::errc::invalid_argument);
    }
    newBlocks.push_back(std::move(bse));
  }
  return std::error_code();
}

std::error_code getNewBlocksFromCore(
    ICore& core,
    std::vector<Crypto::Hash>& knownBlockIds,
    std::vector<block_complete_entry>& newBlocks,
    uint32_t& startHeight) {
  if (knownBlockIds.empty()) {
    return std::make_error_code(std::errc::invalid_argument);
  }

  if (knownBlockIds.back() != core.getBlockIdByHeight(0)) {
    return std::make_error_code(std::errc::invalid_argument);
  }

  uint32_t totalBlockCount;
  std::vector<Crypto::Hash> supplement = core.findBlockchainSupplement(
      knownBlockIds, COMMAND_RPC_GET_BLOCKS_FAST_MAX_COUNT, totalBlockCount, startHeight);

  for (const auto& blockId : supplement) {
    assert(core.have_block(blockId));
    auto completeBlock = core.getBlock(blockId);
    assert(completeBlock != nullptr);

    block_complete_entry be;
    be.block = Common::asString(toBinaryArray(completeBlock->getBlock()));

    be.txs.reserve(completeBlock->getTransactionCount());
    for (size_t i = 0; i < completeBlock->getTransactionCount(); ++i) {
      be.txs.push_back(Common::asString(toBinaryArray(completeBlock->getTransaction(i))));
    }

    newBlocks.push_back(std::move(be));
  }

  return std::error_code();
}

}
