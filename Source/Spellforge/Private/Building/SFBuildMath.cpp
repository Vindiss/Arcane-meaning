// SpellForge - calculs de placement (sf-06).

#include "Building/SFBuildMath.h"

float SFBuildMath::SnapAngle(float Angle, float Step)
{
	const float Snapped = Step > 0.f ? FMath::RoundToFloat(Angle / Step) * Step : Angle;
	return FRotator::NormalizeAxis(Snapped);
}

FRotator SFBuildMath::SnapRotator(const FRotator& Rotation, float Step)
{
	return FRotator(SnapAngle(Rotation.Pitch, Step), SnapAngle(Rotation.Yaw, Step), SnapAngle(Rotation.Roll, Step));
}

float SFBuildMath::SupportExtent(const FVector& Extent, const FQuat& Rotation, const FVector& Direction)
{
	return FMath::Abs(FVector::DotProduct(Rotation.GetAxisX(), Direction)) * Extent.X
		+ FMath::Abs(FVector::DotProduct(Rotation.GetAxisY(), Direction)) * Extent.Y
		+ FMath::Abs(FVector::DotProduct(Rotation.GetAxisZ(), Direction)) * Extent.Z;
}

FVector SFBuildMath::PivotAgainstSurface(
	const FVector& Contact, const FVector& Normal, const FQuat& Rotation, const FVector& BoxCenter, const FVector& Extent)
{
	return Contact + Normal * SupportExtent(Extent, Rotation, Normal) - Rotation.RotateVector(BoxCenter);
}

float SFBuildMath::SnapToCells(float Coord, float HalfSize, float CellSize)
{
	if (CellSize <= 0.f)
	{
		return Coord;
	}
	// 1 cm de tolérance : un objet de 100,4 cm ne doit pas occuper deux cases.
	const int32 Cells = FMath::Max(1, FMath::CeilToInt((2.f * HalfSize - 1.f) / CellSize));
	const float HalfCells = Cells * 0.5f;
	return (FMath::RoundToInt(Coord / CellSize - HalfCells) + HalfCells) * CellSize;
}
