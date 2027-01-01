#pragma once

#include "CoreMinimal.h"

/**
 * @brief Stable column identifiers shared by the validator table and row widgets.
 */
namespace ValidatorListColumns
{
	static const FName ColumnID_Type("Type");
	static const FName ColumnID_Name("Name");
	static const FName ColumnID_State("State");
	static const FName ColumnID_Enabled("Enabled");
} // namespace ValidatorListColumns
